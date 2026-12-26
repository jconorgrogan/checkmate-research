# Chess vampires and the parity of legal positions

Andrew Buchanan (“Laska”) asked whether the number of legal chess positions is odd or even. Miguel Ambrona's examples and passage analyses show how a game can retain a trace of who moved first. Elliot Glazer drew attention to the parity problem. Here we separate three quantities that can otherwise look surprisingly alike:

* **Position parity** counts every distinct reachable state once, modulo two.
* **Mate imbalance** subtracts Black wins from White wins among distinct checkmates.
* **Turn imbalance** subtracts positions with Black to move from positions with White to move. At mate, White to move means Black has won.

`[T]` marks a deductive proof under the stated hypotheses. `[T(Lean)]` means Lean 4 kernel-verified within the encoded model. `[T[int]]` marks an internal argument with the dependencies described here, `[C]` a finite computation, `[O]` an open question, and `[X]` a refuted claim.

## Why vampires determine parity

Play from the usual start `s` without automatic draw limits. Reflect ranks, exchange colors, and switch turns, carrying castling rights and en passant along. Call this involution τ. A **vampire** is a reachable position `x` for which `τx` is unreachable—equivalently `x` is reachable from `s` and unreachable from the same array with Black starting. A **checkmate vampire** also ends the game in mate. In `(n,p)`, `n` is the number of men including kings and `p` is the number of surviving pawns.

Let `R` be the set reachable from `s`, and `𝒰 = R ∖ τR`. In a finite universe retaining the turn, τ has no fixed point. It pairs the elements of `R ∩ τR`, so **`|R| = 2j + |𝒰|`** for some integer `j` `[T]`. The [Lean 4 proof](lean-checkmate/Checkmate/VampireParity.lean#L620) is `card_reachable_mod2_eq_vampires_mod2_of_turn` (explicitly requiring turn-flip / fixed-point freedom; bare diagrams without turn have fixed points such as the starting array). For checkmates, the checked king determines the turn.

We distinguish four state spaces strictly:
* **`V_leg`**: board, turn, castling rights, and **legally effective** en passant.
* **`V_FEN`**: board, turn, castling rights, and **raw** en passant target after every double push (ignoring move counters).
* **`V_{board+stm}` & `V_{0,leg}`**: projected board + turn at the endpoint, and no-castling chess starting with empty rights (`cr = 0`).
* **`V_full`**: Official FIDE 75-move / 5-fold draw rules.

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

`[T(Lean)]` [`Chess960Parity.lean`](lean-checkmate/Checkmate/Chess960Parity.lean#L2179) kernel-checks forward reachability and checkmate for both positions under both en passant conventions, plus a 38-ply game to the reflected **board** with `k` instead of `KQk` ([`tau_mvamp30_board_only_paired_38ply`](lean-checkmate/Checkmate/Chess960Parity.lean#L2258)). Thus `E₃` (pointwise full-state checkmate symmetry) is **refuted `[X]`**, while [board-only pairing](UNIVERSAL_WB_THEOREM.md#1-counting-mating-diagrams) remains open.

## The mate catalog

### 1. Certification of `P2-01` exports (`21,626 / 21,626`, `0` ghosts)
Cold-audited verification in [`A04`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) individually replayed and ran clock-unpruned opposite-start exclusion on every single exported record from `P2-01` (closing `A10`'s concern about `p2_01_common.hpp`'s one-predecessor shortcut [`p2_01_common.hpp`](tracks/phase2/p2_01/p2_01_common.hpp#L656) and [`p2_01_dual_verify_python.py`](tracks/phase2/p2_01/p2_01_dual_verify_python.py)):

| Men, pawns | `P2-01` export file | White wins | Black wins | Total | `A04` Ghosts / Paired / Unresolved |
|---|---|---:|---:|---:|---:|
| `31,16` | [`vampires_31p_all_exact.txt`](tracks/phase2/p2_01/vampires_31p_all_exact.txt) (contains [`vampires_31p.txt`](tracks/phase2/p2_01/vampires_31p.txt)) | 7,737 | 7,737 | 15,474 | `0 / 0 / 0` |
| `30,16` | [`vampires_30p.txt`](tracks/phase2/p2_01/vampires_30p.txt) | 2,886 | 2,886 | 5,772 | `0 / 0 / 0` |
| `30,15` | [`vampires_30_15_gxf3.txt`](tracks/phase2/p2_01/vampires_30_15_gxf3.txt) | 190 | 190 | 380 | `0 / 0 / 0` |
| **Union** | **Balanced under `Ψ` on this subset (`Δ = 0`)** | **10,813** | **10,813** | **21,626** | **`0 / 0 / 0`** |

### 2. Refutation of `Ψ = τ ∘ T_*` and exact odd imbalances (`A04`)
Define `T_*` on a mate by choosing the first file in `(a, f, h)` on the mating side whose home and one-step squares hold one friendly pawn and one vacancy, toggling that pawn, and setting `Ψ = τ ∘ T_*`. While `Ψ` is an involution on the restricted `21,626`-row export above, [`A04`](reports/phase3/a04_astra_psi_and_vleg_checkmate_audit.md) **refuted (`[X]`)** `Ψ` on complete closed templates (`M = 0..12`, **`0` unknowns**):

| Complete closed template (`M = 0..12`, `0` unknowns) | Candidates | White wins | Black wins | Total | `Δ = W − B` | Parity | Status |
|---|---:|---:|---:|---:|---:|---|---|
| **`E31` — `Rb1` arm** (`15,474` old + **`4,816`** omitted double checks, sharp max `M = 6`) | 348,120 | 10,145 | 10,145 | 20,290 | `0` | Even | `[T/C]` |
| **`E31` — `Ra2` arm** (previously omitted rook arm) | 154,720 | 5,025 | 5,022 | 10,047 | **`+3`** | **ODD** | `[T/C]` |
| **Complete `E31` (`Ra2 ∪ Rb1`, `798,157` replays)** | **502,840** | **15,170** | **15,167** | **30,337** | **`+3`** | **ODD** | **`[T/C]` (no bijection exists)** |
| **Locked `Ra2` `E30` (modes 2–8)** | 7,372 | 8 | 8 | 16 | `0` | Even | `[T/C]` |
| **Complete Locked `(30,15)` `g2×f3` GX (mobile light bishop)** | **412,751** | **3,017** | **2,914** | **5,931** | **`+103`** | **ODD** | **`[T/C]` (no bijection exists)** |

* **Why `E31` has exact `Δ = +3`:** On the `Ra2` arm, `8 W / 8 B` mates are syntactically locked (all three files `a, f, h` blocked), `5,001 W / 5,001 B` have canonical partners, `13 W / 13 B` fail their first switch `f` but succeed on `h`, and **exactly 3 White wins (`G5` at `M=5`, `G6a` and `G6f` at `M=6`, see [`a04_e31_missing.tsv`](data/phase3/a04_e31_missing.tsv))** have only `f` free—yet pulling `f3 → f2` opens `f3` as a knight staging square for `Nh4`, making the toggled mate reachable from **both** starters (`P`) rather than being an opposite-color vampire!
* **Why `P2-01` missed `4,816` `Rb1` mates:** `p2_01_deep_31p.cpp` rejected checking knights before testing double check (`Nf7–d6+` uncovering `Qg6` or `Qh5`), missing `4,816` valid `Rb1` vampires including `404` at `M = 6` (refuting `P2-01`'s claimed `M ≤ 5` cutoff).
* **Global unrestricted balance stays `[O]`:** `Δ(31,16) = +3 + Δ(R_{31})` and `Δ(30,15) = +103 + Δ(R_{15})`. Whether the unenumerated complements cancel or preserve these imbalances remains open (`[O]`).

### 3. Twenty-ply world-minimum tie (`A04`)
Three distinct full-state checkmate vampires tie at **20 plies** (Black wins; White counterparts take 21 plies), with zero vampires by ply 19 across the tested E and relaxed F envelopes (`A04` §7, disproving `P2-01`'s old 24/25-ply lower bound for `F1`):

1. **`M_B_VAMP_31` (`KQk`, 20 plies):** `b1a3 b8c6 a3c4 a8b8 c4b6 c6a5 b6a8 g8f6 g1f3 f6g4 f3e5 g4e3 e5c4 a5c6 c4b6 c7b6 f2f3 d8c7 h2h3 c7g3` ([`retro_verify_seeds.py`](tracks/phase2/p2_01/retro_verify_seeds.py)).
2. **`M_KQKQ_30_B` / `M_KQkq_30` (`KQkq`, 20 plies, Mechanism F):** `1. Na3 Nf6 2. Nc4 Ne4 3. Nb6 axb6 4. Nf3 Nc6 5. Ne5 Na7 6. Nc4 Nc3 7. Na5 Nb5 8. Nc6 dxc6 9. f3 Qd6 10. h3 Qg3#` (`r1b1kb1r/npp1pppp/1pp5/1n6/8/5PqP/PPPPP1P1/R1BQKB1R w KQkq -`, [`verify_p2_04_python.py`](tracks/phase2/p2_04/verify_p2_04_python.py)).
3. **Locked `Ra2` `Ψ`-orphan (`KQk`, 20 plies, new in `A04`):** `b1a3 a7a6 a3c4 a8a7 c4b6 b8c6 b6a8 c6e5 g1h3 e5g4 h3f4 g4h6 f4d5 g8f6 d5b6 c7b6 f2f3 d8c7 h2h3 c7g3` (`N1b1kb1r/rp1ppppp/pp3n1n/8/8/5PqP/PPPPP1P1/R1BQKB1R w KQk -`).

## The rights-free cage

In the rights-free opening cage (`W1` in `V6`), the twelve `b`–`g` pawns and four bishops stay home, and king/queen/rook/seal/knight constraints fix the starter by a parity invariant with zero internal checkmates.

`[C]` Three independent engines (`V6`, [`cr_c0w1_bfs.log`](tracks/phase2/p2_12/cr_c0w1_bfs.log), and [`A03`](reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md)) reproduce the exact directed BFS over `480` strata, `16,875` frames, and `2,327,464,500` candidate placements (`2,082,209,125` static legal `Φ=0` minus `3,034,750` double checks minus `930` zero-indegree GoEs [`466 + 464`], `0` deeper unreachable states):
* **Exact `W1` interior:** **`1,039,588,159` WTM + `1,039,585,286` BTM = `2,079,173,445` (ODD)** (`Δ_turn = +2,873`).
* **Raw-EP boundary accounting:** Adding `10,120,119,148` raw double-push fringe records plus [`780` `A_+(R3)` records](tracks/phase2/p2_12/a_plus_r3_cleanroom.tsv) (`392` WTM + `388` BTM, `A_- = 0`) gives **`6,099,637,517` WTM + `6,099,655,856` BTM = `12,199,293,373` (ODD)**.
* **`[T(Lean)]` Combinatorial core:** [`c0_w1_parity_odd`](lean-checkmate/Checkmate/VampireInvolutionTower.lean#L8120) proves `cardP finiteTypeC0State C0ReachModel % 2 = 1` with zero `Classical.choice` (`[propext, Quot.sound]`).

| Proposed unpaired set | Computed core/boundary count | Parity | Global completeness status (`A03` audit) |
|---|---:|---|---|
| `𝒰_{0,leg}` | `2,079,173,445` | **ODD** | **`[C]`/`[P]` → global exterior `[O]`** (`P2-03` completeness proof `[X]`) |
| `𝒰_{0,FEN}` | `12,199,293,373` | **ODD** | **`[C]`/`[P]` → global exterior `[O]`** (`V8` converse quantifier gap `[X]`) |
| `𝒰_{board+stm}` | `2,079,173,445` | **ODD** | **`[C]`/`[P]` → global exterior `[O]`** (castling-corridor counterexamples `[X]`) |

**Hostile audit verdict (`A03`):** All **119 / 119** adversarial triage cases flagged against [`cr0_constructive_pairer.hpp`](tracks/phase2/p2_03/cr0_constructive_pairer.hpp) (`94` constructor misses [`84` first exits + `10` games] + `13` unlisted raw-none repairs + `12` known `A+` fibers) were resolved with independent `python-chess 2.1.0` dual-starter replays ([`verify_key_witnesses_py.py`](tracks/phase2/p2_03/verify_key_witnesses_py.py)), finding **`0` new vampires**. Nevertheless, [`A03`](reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md) **refuted (`[X]`)** `P2-03`'s claimed unconditional global proof (`Program 1` sampled `<0.0005%` of `56,122,368,930` directed boundary edges, castling-corridor attacks such as `a2` attacking `b1` break the 5-move king cycle, and `V6 §4.4`'s same-turn reflection creates illegal nonmover checks). Thus both odd integers remain unrefuted numerical conjectures pending a genuine global exterior covering proof (`[O]`).

## Exact solutions of Buchanan's symmetric Tier-1 clans (`Kk` and `Qq`)

Unlike `P2-03`, both self-reflecting Tier-1 castling clans (`Kk` and `Qq`) were solved **completely over the entire clockless legal graph** with **`open = 0`** and **zero dependency** on `P1`, `P2-03`, or sampled boundaries:

| Clan | Mask | Repaired Core (`V4 + H4/H5 [+ Reg II]`) | Exterior Leaks (Depth) | Exact Total `|𝒰|` | `|R(s_0)| mod 2` | Checkmates | Controlling record |
|---|---:|---:|---:|---:|---|---|---|
| **`Kk`** (`[T[int]]`) | `5` | `3,120,095,216` (`3,115,422,576 + 4,672,640`) | `3,361,230` (`9` families, `d=0..5`) | **`3,123,456,446`** (`1,561,730,679` W + `1,561,725,767` B) | **EVEN (`0`)** | **`0`** | [`A01`](reports/phase3/a01_astra_kk_clan_exact.md) · [`final_total.tsv`](data/phase3/a01_kk_final_total.tsv) |
| **`Qq` (`V_leg`)** (`[T[int]]`) | `10` | `698,406,900` (`697,296,940 + 1,107,720 + 2,240`) | `31,742` (`24` strata, `d=0..3`) | **`698,438,642`** (`349,219,846` W + `349,218,796` B) | **EVEN (`0`)** | **`0`** | [`A02`](reports/phase3/a02_astra_qq_clan_exact.md) · [`summary.json`](data/phase3/a02_qq_summary.json) |
| **`Qq` (`V_FEN`)** (`[T[int]]`) | `10` | — (`Δ_FEN = +3,244,987,314`, incl. `69,656` `A+`) | exact | **`3,943,425,956`** (`1,971,711,219` W + `1,971,714,737` B) | **EVEN (`0`)** | **`0`** | [`A02`](reports/phase3/a02_astra_qq_clan_exact.md) §5 |

Both proofs use an exact 8-ply rights reduction (eliminating all parent-clan dependence), forward trapping over every legal rights-preserving successor (`U ⊆ S`), and exhaustive opposite-starter retrograde exclusion (`S ⊆ U`) with `open = 0`. Note that `A02` independently discovered the `h1=N` knight-underpromotion reduction on `Qq` Regime II (`3,200 → 2,240`) and `V7` Fam1 (`1,600 → 1,120`), matching `A07` digit-for-digit!

## Pockets, knight underpromotion, `H4/H5`, and the 16-clan atlas (`A07`)

Cold-audited consolidation in [`A07`](reports/phase3/a07_astra_v7_goe_h4h5_kqkq_audit.md) audited all `43,776` Regime II states (`V5`), all **`2,082,410`** distinct pocket candidates (`1,820,004` historical `V7` + `262,406` extended `H4/H5` pockets, **`0` limited, `0` skipped**), and the exact `H4/H5` cage patch across all 16 castling clans (superseding the raw [`v7_by_cr_exact.tsv`](tracks/phase2/p2_05/v7_by_cr_exact.tsv), [`master_16clan_exact.tsv`](tracks/phase2/p2_05/master_16clan_exact.tsv), [`cr_v7_pockets.cpp`](tracks/phase2/p2_12/cr_v7_pockets.cpp), and [`stepA1_output.txt`](tracks/phase2/p2_04/stepA1_output.txt) baselines):

1. **`V5` Regime II knight-underpromotion break (`[T/C]`):** Discovered **10,656 knight-underpromotion games (`h1=N` and `a1=N`)** supplying opposite-starter histories for `6,384` previously counted `V5` vampires, cutting `V5` from `19,648` to **`13,264`** (`6,632` WTM + `6,632` BTM, **EVEN**).
2. **Full 4-way closure of historical `V7` (`[T/C]`):** Across `1,820,004` generated candidates, `A07` removed **`41,739` true Gardens of Eden** and **`57,032` paired non-vampires**, leaving **`1,721,233`** White-only vampires (`860,881` WTM + `860,352` BTM, **ODD** — odd solely in `KQq`). On `KQkq`, `451,772` raw → `428,280` White-only (`8,936` GoEs + `14,556` paired, rescuing `176` pairs among `P2-04`'s `9,112` entry rejections).
3. **Exact `H4/H5` cage & pocket repair (`[T/C]`):** Adding `{H4,2}` / `{H5,2}` adds **`+23,858,416`** core vampires (`11,929,238` WTM + `11,929,178` BTM, **EVEN**; **`0` impact on `cr = 0`**) plus **`+240,142`** extended `H4/H5` pocket vampires (`120,138` WTM + `120,004` BTM, **EVEN**; `13,934` GoEs, `8,330` paired).

### Corrected 16-clan known-core master table ([`a07_16clan_master_exact.tsv`](data/phase3/a07_16clan_master_exact.tsv))

**Known-core grand total flips from ODD (`22,742,531,927`) to EVEN:** **`22,766,285,188`** Core / **`22,766,525,330`** Expanded. (For `Kk` and `Qq`, the full clan totals including all exterior leaks are given above in `A01` and `A02`; exterior tails of the other 13 nonzero clans remain open.)

| Mask | Rights | Core (`V4 + V5_corr + V6 + V7_corr + H4/H5`) | Core mod 2 | Expanded (`Core + H4/H5 ext pockets`) | Expanded mod 2 | Full Clan Status |
|---:|---|---:|---:|---:|---:|---|
| `0` | `–` | `2,079,173,445` | `1` | `2,079,173,445` | `1` | Core exact (`A03`), exterior `[O]` |
| `1` | `K` | `2,550,596,723` | `1` | `2,550,596,723` | `1` | Core exact (`A07`), exterior `[O]` |
| `2` | `Q` | `1,204,734,791` | `1` | `1,204,734,791` | `1` | Core exact (`A07`), exterior `[O]` |
| `3` | `KQ` | `1,048,796,372` | `0` | `1,048,796,372` | `0` | Core exact (`A07`), exterior `[O]` |
| `4` | `k` | `2,550,597,596` | `0` | `2,550,597,596` | `0` | Core exact (`A07`), exterior `[O]` |
| `5` | `Kk` | `3,120,095,216` | `0` | `3,120,095,216` | `0` | **EXACT FULL CLAN = `3,123,456,446` EVEN (`A01`)** |
| `6` | `Qk` | `1,476,759,352` | `0` | `1,476,759,352` | `0` | Core exact (`A07`), exterior `[O]` |
| `7` | `KQk` | `1,282,539,924` | `0` | `1,282,603,597` | `1` | Core exact (`A07`), exterior `[O]` |
| `8` | `q` | `1,204,734,564` | `0` | `1,204,734,564` | `0` | Core exact (`A07`), exterior `[O]` |
| `9` | `Kq` | `1,476,759,396` | `0` | `1,476,759,396` | `0` | Core exact (`A07`), exterior `[O]` |
| `10` | `Qq` | `698,408,020` | `0` | `698,408,020` | `0` | **EXACT FULL CLAN = `698,438,642` EVEN (`A02`)**\* |
| `11` | `KQq` | `607,272,521` | `1` | `607,303,442` | `0` | Core exact (`A07`), exterior `[O]` |
| `12` | `kq` | `1,048,797,520` | `0` | `1,048,797,520` | `0` | Core exact (`A07`), exterior `[O]` |
| `13` | `Kkq` | `1,282,543,252` | `0` | `1,282,606,909` | `1` | Core exact (`A07`), exterior `[O]` |
| `14` | `Qkq` | `607,271,328` | `0` | `607,302,287` | `1` | Core exact (`A07`), exterior `[O]` |
| `15` | `KQkq` | `527,205,168` | `0` | `527,256,100` | `0` | Core exact (`A07`), exterior `[O]` |
| **Σ** | **All** | **`22,766,285,188`** | **`0` (EVEN)** | **`22,766,525,330`** | **`0` (EVEN)** | **Global all-clan `V_leg` parity `[O]`** |

\*In `A07`'s table, `Qq` Core (`698,408,020`) includes the `1,120` `V7` Fam1 active-EP states that `A02` accounts under exterior (`698,406,900 + 1,120 = 698,408,020`), so `A02` and `A07` agree to the exact integer!

**`[O]`** The global parity of all standard `V_leg` positions across all 16 castling clans remains open.

## Chess960 parity

Chess960 labels its starting arrays `SP0` through `SP959`. With rights intact, [`all_108_classS_chess960_even_parity`](lean-checkmate/Checkmate/Chess960Parity.lean#L2921) proves global zero-vampire even parity in Lean 4 for all **108 Class-S** starts via a 13-ply turn reversal. With castling disabled (`cr = 0`), [`A08`](reports/phase3/a08_astra_chess960_audit_and_expansion.md) completes a **`960/960` mixed-scope classification (`884` EVEN / `76` ODD)** ([`a08_chess960_484_summary.tsv`](data/phase3/a08_chess960_484_summary.tsv)):

| Group | Starts | Scope | Even | Odd | Evidence |
|---|---:|---|---:|---:|---|
| **`Class S₀`** | **476** | **`[T]` Global no-castling chess** | 476 | 0 | [`p2_13_verify_s0_476.cpp`](tracks/phase2/p2_13/p2_13_verify_s0_476.cpp) & `A08` §4 (`296/116/52/12` at lengths `13/17/21/25`) |
| `PURE-HOME` (`PH`) | 68 | `[T]`/`[C]` inside conservative cage `D(A)` (`[O]` globally) | 32 | 36 | [`pure_home_68_exact_results.csv`](tracks/phase2/p2_13/pure_home_68_exact_results.csv) (`1,506,810,340` sum, correcting `877M`) |
| `DEAD-ONLY` | 76 | `[T]`/`[C]` inside `D(A)` (`[O]` globally) | 68 | 8 | Literal search (`12` overlaps; supersedes [`p2_13_dead_only_76.py`](tracks/phase2/p2_13/p2_13_dead_only_76.py)) |
| `seal` / `P1` / `P2` / `P3` | 340 | `[T]`/`[C]` inside `D(A)` (`[O]` globally) | 308 | 32 | `94` literal searches + `246` verified transfers (`#518` = `2,079,173,445` odd) |
| **All 960 (Mixed Scope)** | **960** | **`476` `[T]` global + `484` `[T]`/`[C]` in `D(A)`** | **884** | **76** | **`A08` §5; global maximality beyond `476` is `[O]`** |

* **Refutation of naive `J`-fixed-point rule (`[X]`):** On `16` arrays (`DEAD`: `406, 742`; `P1`: `37, 38, 53, 390, 758, 906, 918, 922`; `P2`: `54, 902`; `P3`: `55, 71, 882, 898`), the unmatched term `M = |S ∖ J(S)|` is odd, refuting `R ≡ F (mod 2)`. `A08` §2 proves the exact corrected identity **`R ≡ U_in ≡ F + M (mod 2)` (`[T]`)**.
* **Global checkmate asymmetry (`[T]`):** Separately from position parity, [`#65` and `#891`](UNIVERSAL_WB_THEOREM.md#4-chess960) have `W − B = −16` across the entire `(32,16)` layer, and all **10/10** odd-total `(32,16,KQkq)` starts (`#64/#895` `Δ = −23`; `#397/#760`, `#398/#756`, `#448/#703`, `#493/#568` `Δ = −3` each; [`p2_13_audit_64_332_all10.cpp`](tracks/phase2/p2_13/p2_13_audit_64_332_all10.cpp)) are certified across `263,625,535` exits with `104/104` dual residuals `python-chess` replayed.
