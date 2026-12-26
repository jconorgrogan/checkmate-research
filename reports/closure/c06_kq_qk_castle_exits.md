# C6 · Kq and Qk castling exits and the double-castle chain

**FINAL — 100.000000% CLOSED** · 26 December 2026

All **484,353,995** legal effective-EP castling exits from the White-start-only Kq and Qk sets reach the paired set with the opponent's exact remaining right. **0 open, 0 unpaired checkmates, 0 verification failures.** The raw-FEN count is **2,879,311,458** legal exits, all paired. The result includes the full C1 ledger and every long castle. Gates 1–4 pass for C6.

[Track](../../tracks/closure/c06_kq_qk_castle_exits/) · [Effective totals](../../tracks/closure/c06_kq_qk_castle_exits/out/totals.tsv) · [Raw totals](../../tracks/closure/c06_kq_qk_castle_exits/out/raw_totals.tsv) · [Reconciliation](../../tracks/closure/c06_kq_qk_castle_exits/out/reconcile.log) · [SHA-256 manifest](../../tracks/closure/c06_kq_qk_castle_exits/out/SHA256SUMS)

| Literal source | Move | Landing | Core exits | Exterior beyond Core | Legal | Paired | Open | Unpaired Mates |
|---|---|---|---:|---:|---:|---:|---:|---:|
| Kq (9) | e1g1 | P_q (8) | 242,139,260 | 37,422 | 242,176,682 | 242,176,682 | 0 | 0 |
| Kq (9) | e8c8 | P_K (1) | 0 | 52 | 52 | 52 | 0 | 0 |
| Qk (6) | e8g8 | P_Q (2) | 242,139,796 | 37,413 | 242,177,209 | 242,177,209 | 0 | 0 |
| Qk (6) | e1c1 | P_k (4) | 0 | 52 | 52 | 52 | 0 | 0 |
| **Total** | | | **484,279,056** | **74,939** | **484,353,995** | **484,353,995** | **0** | **0** |

## Gate 1 · Complete source domain — PASS

For each exact rights mask, W and B contain the keys reachable from the orthodox full-rights array with White or Black starting. P = W ∩ B and U = W ∖ B. Keys have placement, turn, rights and EP. Effective EP retains a skipped square only for a legal EP capture. Raw FEN records every double push. Clocks, repetition and automatic draw stops are excluded. Each count is a legal source-key/move edge from U. Several edges can share a destination. The paired source set is closed under legal moves. Rank reflection with colour exchange flips turn, starter, EP rank and rights colours while preserving files and castle wing. It covers the Black-only difference without adding it to these counts.

[C1's exact source census](c01_kq_qk_exact.md) supplies the reachability classification. Its 22 published SHA-256 checks passed. The final `open.tsv` has zero bytes and both mate rows are zero. The literal effective turn totals are 738,522,824 WTM and 738,555,452 BTM for Kq, 738,553,178 WTM and 738,524,920 BTM for Qk. The union contains 2,954,156,374 keys.

| Family | Kq keys | Qk keys | Kq short | Kq long | Qk short | Qk long |
|---|---:|---:|---:|---:|---:|---:|
| V4 | 1,474,481,996 | 1,474,481,952 | 241,676,304 | 0 | 241,676,832 | 0 |
| H4/H5 increment | 2,275,480 | 2,275,480 | 462,476 | 0 | 462,484 | 0 |
| Corrected V5 | 1,280 | 1,280 | 320 | 0 | 320 | 0 |
| Fam1 effective EP | 640 | 640 | 160 | 0 | 160 | 0 |
| **Core subtotal** | **1,476,759,396** | **1,476,759,352** | **242,139,260** | **0** | **242,139,796** | **0** |
| Exterior beyond Core | 318,880 | 318,746 | 37,422 | 52 | 37,413 | 52 |
| **LEGAL** | **1,477,078,276** | **1,477,078,098** | **242,176,682** | **52** | **242,177,209** | **52** |

C1's 638,906 sparse rows split into 319,520 Kq and 319,386 Qk. They include all 1,280 Fam1 keys. Adding V4, patch, V5 and all sparse rows once gives the same census as Core plus non-EP exterior. The sparse castle file has **75,259** data rows. In Kq, 37,582 are e1g1 and 52 are e8c8. In Qk, 37,573 are e8g8 and 52 are e1c1. Subtracting 160 short EP exits per mask gives the exterior column above. All long exits occur at depth three.

### Audit of the S3 evidence

The S3 report (`phase5/s03_astra_kq_qk_and_tier1_castling_closure.md`, working-tree archive) and source (`s03_kq_qk_and_castling_closure/`, working-tree archive) distinguish the solver from the exit audit. The saved `input/exterior.txt` has 31,742 Qq keys. The compressed leaks and 116 continuation records are Kk. The mixed binary required by the saved tools was absent. The castle log ends at Kk's 943,167 residual and exterior events. The 20 saved `castles.tsv` and `castle_open.tsv` events are Qq. All 1,302 castle paths are Kk examples, with the last suffix truncated. The 769 walks are mixed examples. No original open key occurred on the available paths, including intermediate plies. C5 supplies the 20 Qq pairs.

S3's `castles.cpp` invokes the inverse dense census in `post.hpp` and legality checks for meeting and sparse sources. The long-side c-bishop blocks the dense long castle. The samples are diagnostic. Bounded searches in `joins.hpp` produce positive evidence only. The saved run by itself supplied neither complete mixed-source coverage nor completed mixed joins.

C6 rebuilt the S3 checkpoint from the 500,000-node run of `solve.cpp`. It found 13,728 Core frames with 2,050,307,032 products and 605,840 envelope frames with 87,703,129,984 products. The parallel run reached 638,830 keys with 43 open occurrences. Starting at all 365,366 depth-zero keys, `baseline.cpp` followed preserving moves in that index while withholding the 33 original roots. This removed 16 roots and 44 descendants, recovering 638,770 records and matching the historical depth/turn rows. The historical binary was unavailable for direct comparison. **Every one of those 638,770 records now matches C1 byte for byte by key**, including starter and depth. C1's completed classification supersedes the search cutoff. C6 uses C1 and the underlying A7 Core theorem for negative reachability.

## Gate 2 · Exact destination pairing — PASS

Normalize to Kq. Starter index 0 is literal Kq. Index 1 maps to literal Qk by rank reflection and colour exchange. The source castle supplies one history. The other must reach the same placement, turn, remaining right and empty EP field. A proof reaching cr = 0 or the wrong starter would fail this test.

* **Dense census.** `core.cpp` iterates the saturated V4 and patch cells in the forward direction. It verifies Bc8, empty f1/g1, safe e1/f1/g1, the played king and rook move, both kings' safety, turn, rights and EP. It matches the inverse post traversal on totals, direct hits and the entire residual set. A fresh C++20 rebuild in `repeat/` reproduced `core.tsv` byte for byte, including 242,138,780 and 242,139,316 dense exits. Sorted residuals and seed paths matched. Both directions use the S3 saturation and post table.
* **Paired post table.** Direct hits number 242,123,200 and 242,123,752. Eight seed keys cover four queen patterns at both turns. Python reconstructs all 16 starter histories with knight tours, home-officer captures, reversible rook moves and legal waits. Each reached turn is stored separately. The post graph propagates paired reachability by alternating legal knight and box-rook moves and pawn arrivals from earlier layers. Occupancy, home walls, the g7 screen and knight attacks protect both kings. Pawn entries are single steps or captures, so these roots and transitions retain raw dash as well. Full frame and sorted mobile code determine membership.
* **Other Core proofs.** Of 31,144 dense misses (15,580 and 15,564), 27,203 joined by reverse suffixes and 3,941 by rook or king shuttles. All 640 V5 exits joined by legal loops. All 320 Fam1 exits have opposite-starter constructions that delay a double push. Equality is required after the castle clears EP.
* **All sparse proofs.** The 75,259 certified suffixes comprise 69,291 post joins, 5,061 repairs, 386 shuttles, 320 EP constructions, 104 long-castle detours, 65 knight routes and 32 lifted paths. `check.cpp` checks each base against the paired post table or the required opposite starter bit, legally replays the suffix and compares the child. Python additionally requires a literal empty raw EP field after the suffix. No failed search certifies a join.
* **Independent move checks.** Local python-chess 2.0.0 replayed all 734 dense samples, 31,144 residuals and 640 V5 events, checked 12,800 meeting keys and reflected bits, and replayed White-only V5 games. C++ covers the full dense table. Python checks every sparse source and event as detailed below.

## Gate 3 · Final reconciliation and raw FEN — PASS

`ingest.py` compared C1's merged `mixed.bin` to `out/baseline.bin` using the four little-endian type/occupancy words and low EP byte. It rejected duplicate keys, removals and starter changes. The difference contains **136** sorted records and equals both `out/delta.bin` and the independently formed branch set. No supplemental binary is appended.

The 33 historical parent edges (`out/ext.touch`, archived by SHA-256) enter by c8h3 for rows 1–32 and g8f6 for row 33. No parent can castle on its turn. C1 confirmed 32 depth-two singles. Row 33 pairs through a knight underpromotion g2g1n and has no castle. Rows 9, 11, 13, 15, 17, 19, 21, 23 and 25–32 admit a short castle. Each mask gains 16 sources at depth two and 52 at depth three, yielding **8 short and 52 long exits per mask**. The short proofs use d7c6 f1e1 c8h3 e1f1 from paired post cells. The long proofs reroute the bishop and delay the knight's arrival until the king has left e8.

Python regenerated all 2,944 preserving edges from these sources. At depth two, 472 children pair and 104 remain single. All 2,368 edges from depth three reach paired keys. Python replayed the 2,840 paired suffixes and 272 additional routes for 136 paired children. The 16 historical frontier tests in `ext.final.tsv` are counted only via the delta. The final split is 75,139 original sparse events plus 120 additions. The wider 512 long and 4,724 short target tests are excluded from the sum.

`reconcile_final.py` decodes every normalized record, checks validity, effective EP and mate, restores literal turn and mask, and re-encodes every row against `Kq.bin` or `Qk.bin`. It compares both literal TSVs by FEN4 and depth, replays all added incoming edges and reconciles counts by depth and turn to `summary.tsv`. It regenerates every legal castle and consumes the corresponding certificate and `castle_sources.tsv` row exactly once, checking side, depth, move, placement, rights, EP and absence of mate. Both streams ended together with zero unmatched entries.

### Raw-FEN accounting

For keys and separately for edges, **RAW = LEGAL + D − active + A+ − A−**. D counts exclusive double-push arrivals. Active removes the effective EP rows already counted. A+ and A− adjust empty-field membership. The source-key totals checked by literal turn are summarized here.

| Mask | LEGAL keys | D | Active | A+ | A− | RAW keys |
|---|---:|---:|---:|---:|---:|---:|
| Kq | 1,477,078,276 | 6,894,872,559 | 640 | 152,156 | 0 | 8,372,102,351 |
| Qk | 1,477,078,098 | 6,894,870,357 | 640 | 152,160 | 0 | 8,372,099,975 |

| Castle | LEGAL exits | D | Active | A+ | A− | RAW paired | Open | Unpaired Mates |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Kq e1g1 | 242,176,682 | 1,197,454,314 | 160 | 25,986 | 0 | 1,439,656,822 | 0 | 0 |
| Kq e8c8 | 52 | 88 | 0 | 0 | 0 | 140 | 0 | 0 |
| Qk e8g8 | 242,177,209 | 1,197,451,405 | 160 | 25,902 | 0 | 1,439,654,356 | 0 | 0 |
| Qk e1c1 | 52 | 88 | 0 | 0 | 0 | 140 | 0 | 0 |

A nonempty raw square determines the last double and predecessor diagram. Prior EP cannot change a double. `raw_dense.py` reconstructs the two mobile axes and starter phase from the frame cache, excludes collisions, checks seals and subtracts holes. In these frames a double cannot answer a knight check. Fixed sliders and the boxed rooks cannot attack the corridor, and a normalized Black double changes neither its occupation nor its knight attacks. The long lane remains blocked. The resulting short replies to dense doubles number 1,197,100,670 and 1,197,097,974. The castle cannot give check in this geometry.

`raw_sparse.py` generates V5 and sparse doubles and their legal castle replies in python-chess. Of 3,168,712 candidate doubles, 8,320 come from the 1,280 sources permitting EP ambiguity. Removing these gives exactly C1's 3,160,392 exclusive nondense doubles, also checked by turn against D after subtracting the dense count. Every other diagram has only one possible effective field. This uses C1's exclusive-fibre classification. The nondense contribution is 353,644 and 353,431 short replies plus 88 long on each side. All 304,316 raw dash additions were checked, with no removals.

A raw source projects to an effective U or P key. A castle ignores the old EP field and clears it. At an effective P source both starters can play the castle. At a U source the certificates above end with actual raw dash. This proves raw pairing even when the effective projection of a raw single is paired. The raw census uses C1's raw membership theorem and a separate recount of castle edges.

## Gate 4 · First castle, surviving right and second castle — PASS

[Phase 3 A1](../phase3/a01_astra_kk_clan_exact.md) and [A2](../phase3/a02_astra_qq_clan_exact.md) provide the symmetric sources. [C5](c05_kk_qq_castle_exits.md) certifies Kk e1g1 → P_k (515,155,817), Kk e8g8 → P_K (515,154,534), Qq e1c1 → P_q (10) and Qq e8c8 → P_Q (10). Its Kk replay checks actual empty EP at the final key. Its dense post graph uses single-step or capturing pawn entries and quiet moves. C6 independently replayed all 40 Qq histories, including the raw dash check. C5 owns the Kk bulk proof. With [C1](c01_kq_qk_exact.md) and the four C6 classes, the eight two-colour two-bit classes account for **1,514,664,366 effective-EP edges from U**, all paired.

**Reduction from higher masks.** Select a history containing a first castle and an opponent right r that survives to a one-bit endpoint or is used on the second castle. Retain exactly the exercised first wing and r up to the first castle. Both kings and both selected original rooks were unmoved and uncaptured. A reversible prefix on the starting array removes all other rights by knight departures, rook steps and returns with interleaved waits. Python verified all 16 masks for both starters, including restored placement, turn and empty EP. Ordinary moves in the original prefix remain legal after deleting unused rights. This includes captures, promotions and EP. A promoted or returned rook cannot restore a right. A castle never captures and never removes an opponent right.

Three bits can drop directly to one when the side holding two rights castles or moves its king. An eligible corner rook capturing an opposing eligible corner rook can also lose two rights. Four bits cannot drop directly to one. A king with both rights is on its home square and cannot capture an opposing home-corner rook in one step. Other moves also lose at most two bits. A four-bit castle, or a three-bit castle by the single-right side, leaves both opposing rights. Projection selects the desired surviving or subsequently exercised wing even when the literal history skipped every two-colour two-bit mask. Same-colour masks 3 and 12 cannot support a later opposing castle if present before the first. The tests in `extras.py` include 7 → 4 and 11 → 8 castles, a 7 → 4 ordinary king move and a 15 → 12 → 0 double castle.

**Consequence.** The projected source lies in P, U or its reflected opposite. In P play the same castle from both histories. In either difference apply C5 or C6 with the appropriate reflection. The result has the same turn, board, exact right r and empty raw EP for both starters. Append the original legal suffix with unused rights stripped. At any exact one-bit endpoint after a prior castle both histories agree. At a second castle r is consumed and both reach P₀. All later legal continuations remain paired, including any terminal position. There are **zero incoming castled vampires in K, k, Q or q** and **every double-castled endpoint is paired** in this clockless graph. The argument pairs reachable endpoints. It makes no claim about equality of the number of individual histories or about a sole castle consuming the last bit.

### Relation to the one-bit censuses

Let F_W and F_B be the fixed-mask sets without a prior castle, and H the endpoints admitting a prior castle from either starter. The result just proved gives W = F_W ∪ H, B = F_B ∪ H, hence U = (F_W ∖ F_B) ∖ H. A castle history can in principle supply a missing starter for a fixed-mask single. Equality with the fixed census therefore also needs a negative overlap check. S1 DESIGN (`s01_q_pair/DESIGN.md`, working-tree archive) and S2 METHOD (`s02_k_pair/METHOD.md`, working-tree archive) describe the distinction.

* [C2](c02_q_pair_exact.md) supplies the extra Q/q check. The Core's boxed bishops exclude a prior opponent castle. In the exterior, `release/retro.hpp::uncastle` tests both wings and blocks a negative proof on a feasible unresolved predecessor, including the raw empty-field query. Raw doubles use the forced predecessor check. With C5/C6 discharging its incoming premise, C2's Q/q combined count is 2,409,483,456 effective (even) and 13,876,330,385 raw (odd).
* [C3](c03_k_pair_exact.md) reports the K/k Core and an incomplete fixed-mask exterior search. [C4](c04_k_pair_castle_exits.md) proves the 1,718 K and 1,720 k outgoing S2 Core residuals reach P₀, completing that obligation among 821,362,143 Core exits. Neither the residual proofs nor incoming closure supplies a full K/k exterior count or its overlap check. No K/k full-clan parity is inferred. The double-castle proof starts with the paired first landing and is independent of that census.

## Evidence and reproduction

All C6 computation ran locally on arm64 macOS with Apple clang 16, C++20, -O3, assertions and Homebrew libomp. The Core loops use four workers. Python is the project's CPython 3.12.7 with chess 2.0.0 and NumPy 2.5.5. The C6 input links resolve to the read-only S3 inputs. `build.sh` also uses `tracks/t20_cleanroom_qc/clean_chess.hpp`. C1 paths below are relative to `../c01_kq_qk_exact/out`. Its [schema](../../tracks/closure/c01_kq_qk_exact/out/SCHEMA.md) defines the binary planes, starter bit, EP and depth.

| File | SHA-256 |
|---|---|
| C1 SHA256SUMS | `005cb417232ef65e013597db607a19e9a1db9f90c894f0db082514dc5b4795c4` |
| C1 mixed.bin | `1eaab507ce5fd0568a5800f9062f6f7d9182fad0ec5a0a6f101bb423fc186d86` |
| C1 Kq.bin | `ebf9cc4810f82c8124e20aebbd04365bffcddfe7a528789303c720f77a9cc7a5` |
| C1 Qk.bin | `58e5e86b9f919aa5113721fb54ab74f1b51374f6c663a02549b7b9056fc3a2ae` |
| C1 castle_sources.tsv | `36d84630cc7f8711babf20737532beb5657daa9d97b9a01b0cf39766339399d3` |
| out/baseline.bin | `b0bff948d39ecbc8f766184ae425b10ca282cb547b174044c8d3dc4f9228caf7` |
| out/delta.bin | `2e481bd334f2f1b5cfde9252d02dae06a639ee3b19273f9ae492ece4bd8481c2` |
| out/delta.final.tsv | `983bcd878015ec5314cfd9de888d26e01ce9d1efbaab09e12cb12e574c36e93f` |
| out/totals.tsv | `bda14dde47b0766cae73ef53bfd49ab9afed0e964988b2c39de8cb67508cb0b2` |
| out/raw_totals.tsv | `1247f81087a4d244b05b5a55c57614c2c4392e016c394fda042559935c20c621` |

Verify the published files first. The manifest covers this report, the C6 programs, S3 evidence, C1 bundle, relevant C5 evidence and the principal outputs. The hash log and manifest itself are excluded.

```bash
cd /Users/computer/checkmate-work/tracks/closure/c06_kq_qk_castle_exits
set -eu
export LC_ALL=C
PY=/Users/computer/checkmate-work/.venv/bin/python
shasum -a 256 -c out/SHA256SUMS
(cd ../c01_kq_qk_exact/out && shasum -a 256 -c SHA256SUMS)
```

To repeat the final audit against the archived C6 checkpoint, run the following in that directory. The fresh Core scan writes to `repeat/`. The remaining steps overwrite local checks and regenerate the final tables.

```bash
bash run.sh build
bash repeat_core.sh >out/repeat.log
bash run.sh ingest ../c01_kq_qk_exact/out >out/ingest.final.log 2>&1
bash final.sh
cat out/totals.tsv out/raw_totals.tsv
```

For a full reconstruction from S3, insert the following after the build and before the fresh Core comparison. Keep the archived branch snapshot and use the pinned sources. Parallel search order may change the regenerated exploration log. The exact ledger comparison, sorted Core checks and closed proof sets are mandatory.

```bash
bash run.sh regen
bash run.sh dense
bash run.sh ext
"$PY" -Bu branch.py out/c1_extend.tsv >out/extend.log
```

The S3 regeneration accepts exit 2 for its historical search frontier. The subsequent C1 stage requires an empty frontier. `out/ledger.log` and `out/baseline_totals.tsv` describe only the reconstructed checkpoint. `out/ingest.final.log` includes intermediate search queues. The authoritative certificates are `dense.final.tsv`, `ext.final.tsv` excluding the frontier probes, and `delta.final.tsv`. Their columns are group, normalized starter, parent, move, child, rule, base and suffix. `out/final.check` checks all 31,784, 75,155 and 120 rows respectively, including the 16 redundant frontier probes during verification. `out/verify.dense`, `out/reconcile.log`, `out/raw_dense.log`, `out/raw_sparse.log` and `out/publish.log` record the independent counts and replay results.

After reproducing and comparing the tables, refresh the run-specific hashes. Logs with elapsed times can differ between runs.

```bash
"$PY" -B manifest.py >out/SHA256SUMS
shasum -a 256 -c out/SHA256SUMS >out/hashcheck.log
```
