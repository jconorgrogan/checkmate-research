# Publication Digest Reconciliation (`turn5_freeze.json` & Native `SHA256SUMS` vs. GitHub Release)

This ledger provides an exact cryptographic bridge between the pre-publication `C15` Turn 5 working-tree freeze (`2,179` files in [`turn5_freeze.json`](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_freeze.json), `380` native manifest rows in [`turn5_checks.json`](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_checks.json), `586` foundation pins in [`evidence.json`](../../tracks/closure/c15_independent_cleanroom_verifier/evidence.json), and `C15` report digests in [`turn5_publish.log`](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_publish.log)) and the published GitHub checkout.

**Zero Mathematical, Numerical, or Code Drift:** Every Lean file, C++20/Python source file pinned at Turn 5, JSON/TSV summary ledger, and native SHA-256 manifest present in this checkout matches its pre-publication SHA-256 **byte-for-byte**. Only `12` closure Markdown reports (`11` in `turn5_freeze.json` plus `c15_independent_cleanroom_verifier.md`) received non-substantive publication hygiene (unlinking omitted multi-GB/working-tree binary paths so zero broken relative links remain, clarifying `"unpaired checkmates"`, adding a publication-context banner and `kQ = Qk` typo fix on `c03`, and clarifying `"formerly open"` on `c12`).

---

## 1. Non-Markdown & Foundation Byte-Exact Preservation Summary

| Audit Scope | Workspace Total (Turn 5) | Present in GitHub Checkout | Byte-Exact Matches | Documented Publication Hygiene Diffs |
|---|---:|---:|---:|---:|
| **Unified Lean `4.37.1` project inputs** (`31` `.lean` source files + `3` configuration files) | `34` | `34` | **`34 / 34`** (`100%`) | `0` |
| **Pinned `tracks/closure/` sources, ledgers, logs & manifests** (`turn5_freeze.json`) | `2,129` | `344` | **`344 / 344`** (`100%`) | `0` |
| **Combined non-Markdown `turn5_freeze.json` files present** | `2,163` | `378` | **`378 / 378`** (`100%`) | `0` |
| **Phase 3 foundation pins present** (`evidence.json`: `a01`, `a02`, `a03`) | `586` | `3` | **`3 / 3`** (`100%`) | `0` |
| **Native `SHA256SUMS` manifests (`11` lists, `turn5_checks.json`)** | `380` | `110` | **`109 / 110`** | **`1`** (`c06_kq_qk_castle_exits.md`, line `21` of `c06`'s `SHA256SUMS`) |
| **Unchanged closure Markdown reports (`turn5_freeze.json`)** (`c04`, `c05`, `c08`, `c13`) | `16` | `15` | **`4 / 15`** | **`11`** (listed in Section 3 below; `c07_cr0_engine_phase1.md` omitted as pre-unified draft) |

- **Key pinned anchors preserved byte-for-byte:**
  - [`reports/phase3/a03_astra_hostile_audit_cr0_odd_parity.md`](../phase3/a03_astra_hostile_audit_cr0_odd_parity.md): `5dd67448199ccf26e3be294acca927f889441bf9e68473363826a0fd471fd6a6` (exact match with `evidence.json`).
  - [`reports/closure/c04_k_pair_castle_exits.md`](c04_k_pair_castle_exits.md): `51ade9570c79a53f69558b969c8746d28e57256466c3ef72b55a045cde881066` (exact match with `turn5_freeze.json` and `C15` Turn 5 table).
  - [`reports/closure/c05_kk_qq_castle_exits.md`](c05_kk_qq_castle_exits.md): `d2e86c98a5d22d54bfdc0fc9a5105573d7fced18a2184e5f2dde5087650689b0`.
  - [`reports/closure/c08_cr0_shard2.md`](c08_cr0_shard2.md): `116e533d9b6d9b9382f0617395188271a782d05997994da37ab56c45aa99bf22`.
  - [`reports/closure/c13_lean_board_only_master.md`](c13_lean_board_only_master.md): `dbf3fdab08c56ee2e014a80925233937234eac636301b2583b293d2f486b6bae`.
  - [`tracks/closure/c03_k_pair_exact/out/result.json`](../../tracks/closure/c03_k_pair_exact/out/result.json): preserved byte-for-byte (see adjacent [`tracks/closure/c03_k_pair_exact/out/README.md`](../../tracks/closure/c03_k_pair_exact/out/README.md) documenting downstream `C4`/`C5`/`C6` completion).
- **Historical assembly script note:** [`tracks/closure/c15_independent_cleanroom_verifier/turn5_publish.py`](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_publish.py) (not in `turn5_freeze.json` or any native manifest) is a historical workspace assembly script referencing the four standalone fragment markdowns (`turn3_findings.md`, `turn4_section.md`, `turn5_prior_report.md`, `turn5_section.md`) already assembled into [`c15_independent_cleanroom_verifier.md`](c15_independent_cleanroom_verifier.md) and removed from this checkout as redundant fragments.

---

## 2. Historical Full-Workspace (`380/380`) vs. Published-Checkout (`109/110`) Native Manifest Verification

During `C15` Turn 5 in the full working tree (which included all multi-GB binary tables and full witness TSVs), all **`380 / 380`** entries across the `11` native SHA-256 manifests verified byte-for-byte ([`turn5_freeze.log`](../../tracks/closure/c15_independent_cleanroom_verifier/turn5_freeze.log)). In this published GitHub checkout, `110` of those `380` manifest targets are present (`270` are omitted large binaries/logs archived by SHA-256):

| Native Manifest | Workspace Rows | Present in Checkout | Byte-Exact Matches | Notes |
|---|---:|---:|---:|---|
| [`c01_kq_qk_exact/out/SHA256SUMS`](../../tracks/closure/c01_kq_qk_exact/out/SHA256SUMS) | `22` | `2` | `2 / 2` | `100%` exact |
| `c02_q_pair_exact/results/local_data.sha256` | `21` | `0` | `0 / 0` | Omitted large TSVs (archived by SHA-256) |
| `c02_q_pair_exact/results/sources.sha256` | `14` | `14` | `14 / 14` | `100%` exact |
| [`c03_k_pair_exact/out/SHA256SUMS`](../../tracks/closure/c03_k_pair_exact/out/SHA256SUMS) | `7` | `2` | `2 / 2` | `100%` exact (`result.json`, `summary.tsv`) |
| [`c04_k_pair_castle_exits/SHA256SUMS`](../../tracks/closure/c04_k_pair_castle_exits/SHA256SUMS) | `21` | `11` | `11 / 11` | `100%` exact |
| `c05_kk_qq_castle_exits/out/manifest.sha256` | `68` | `23` | `23 / 23` | `100%` exact |
| [`c06_kq_qk_castle_exits/out/SHA256SUMS`](../../tracks/closure/c06_kq_qk_castle_exits/out/SHA256SUMS) | `167` | `40` | `39 / 40` | Line `21` is `c06_kq_qk_castle_exits.md` (markdown hygiene below) |
| [`c07_cr0_engine_and_shard1/unified/manifest.sha256`](../../tracks/closure/c07_cr0_engine_and_shard1/unified/manifest.sha256) | `16` | `8` | `8 / 8` | `100%` exact |
| [`c07_cr0_engine_and_shard1/audit/physical_sha256.txt`](../../tracks/closure/c07_cr0_engine_and_shard1/audit/physical_sha256.txt) | `10` | `3` | `3 / 3` | `100%` exact |
| [`c07_cr0_engine_and_shard1/audit/sha256.txt`](../../tracks/closure/c07_cr0_engine_and_shard1/audit/sha256.txt) | `22` | `7` | `7 / 7` | `100%` exact |
| [`c12_hostile_board_only_hunter/SHA256SUMS`](../../tracks/closure/c12_hostile_board_only_hunter/SHA256SUMS) | `12` | `0` | `0 / 0` | Omitted multi-MB TSVs (archived by SHA-256) |
| **Total (`11` manifests)** | **`380`** | **`110`** | **`109 / 110`** | **`1` documented Markdown-only hygiene edit (`c06` report)** |

---

## 3. Published Closure Markdown Reports Differing from Pre-Publication Freeze Digests

Every report below retains `100%` of its verified counts, proofs, tables, and conclusions unchanged; only non-substantive publication hygiene edits were applied:

| Published Closure Report | Pre-Publication SHA-256 (`turn5_freeze.json` / `turn5_publish.log`) | Final Published SHA-256 (GitHub Release) | Exact Non-Substantive Publication Hygiene |
|---|---|---|---|
| [`c01_kq_qk_exact.md`](c01_kq_qk_exact.md) | `710b3695357739fa5e410f705ccc966fd14fdb4a120f2044ef19cc8b6ec9ec64` | `dd0a8b3f4ff5be205cfb7b82dcb3dad714f9a9305c3a4115d14205cdeab7d214` | Clarified `"zero mates"` / `"zero checkmates"` -> `"zero unpaired checkmates"` (`2` lines). |
| [`c02_q_pair_exact.md`](c02_q_pair_exact.md) | `23cbc9bda9b0de29766d29e0cbf7b06918bef247ee041ac884c4da0fd3dfcf8d` | `5274e68e1e9f944021d112ab71ca1b95df4ebe2223081b381aa54b746aa0d566` | Clarified `"0 mates"` / `"zero mates"` -> `"0 unpaired checkmates"` / `"zero unpaired checkmates"` (`3` lines). |
| [`c03_k_pair_exact.md`](c03_k_pair_exact.md) | `c87a85e0bf738e2bdba4f7d5136d87247353805aa584360d86b2373a2205e15d` | `d7d3da3ae9877f6899a6ed8df425d5152c52b5da969e796d11490e8d8befa651` | Added `C4`/`C5`/`C6`/`C15` publication-context banner; fixed `qk = Qk` -> `kQ = Qk`; clarified `"zero unpaired checkmates"`; unlinked `8` omitted-artifact links. |
| [`c06_kq_qk_castle_exits.md`](c06_kq_qk_castle_exits.md) *(also `c06/out/SHA256SUMS:21`)* | `264384462107c77aafdf9b7f58a1b869e1d8db09814fb0b555a5ec691985e2f6` | `05369f25931464c7d72a1044102bf8d7c004139a75a909522d21e3484ad1ba50` | Clarified `"0 unpaired checkmates"` / `Unpaired Mates` headers; unlinked `5` omitted Phase 5 / working-tree links. |
| [`c07_cr0_full_unified.md`](c07_cr0_full_unified.md) | `2b2166e8bcf527f6dc924b531040c3589ee9f470bdf395b3c4807cb7427fbcac` | `fe08b6313f2ca8338b6af34fa7c0f76e8d5c6763c838b2f97ff2f59a52e73d15` | Unlinked `9` omitted binary/log links (archived by SHA-256). |
| [`c07_cr0_shard1.md`](c07_cr0_shard1.md) | `7b722cfdb80c69e6366ce7b57bb24f2af1624cc327cf51d3efa7f55513a9f973` | `2514574f12e2e058eba6b666f24c23677b455c640cfff924a823799a94592033` | Unlinked `21` omitted binary/log/draft links (archived by SHA-256). |
| [`c09_cr0_shard3.md`](c09_cr0_shard3.md) | `9c0a63dc0c73daace265af2b5046582dabc1d95a161340ddfd9eb760bc6b7175` | `7af823d73e28f7caf8ef923bfb11414407c761c30b3afd29abe6a92e6cc57ea2` | Unlinked `9` omitted binary/log links (archived by SHA-256). |
| [`c10_cr0_shard4_and_returns.md`](c10_cr0_shard4_and_returns.md) | `20650e673cb014109681901810a0ff85e3a4204a99bdffa25ef913bd13abeaf2` | `8f6f4999ac4259d983f84ded3749e369ffe6f327f4d823902d2d7cc48e1d33ff` | Unlinked `9` omitted binary/log links (archived by SHA-256). |
| [`c11_cr0_exterior_closure.md`](c11_cr0_exterior_closure.md) | `64e34db9cf6f935a8e4920ea87b4004640b67b490ded4c4f127addb5dcd8ac3e` | `99ba7935d8312cf6e90e32c5624060867af6aaabd5bc5459253e7bd85ee235c4` | Remapped `C7 solve.cpp` to `tracks/closure/c07_cr0_engine_and_shard1/solve.cpp`; unlinked `16` omitted log/TSV/draft links. |
| [`c12_hostile_board_only_hunter.md`](c12_hostile_board_only_hunter.md) | `be7af2c922a0f7903df96195928b94ff256aa620c542589436d0d914254a9408` | `e95abde0b0a860b0b9be0ce447083d01aad70ca51a9b1cb5653f9a3093cb3e90` | Clarified `"3,438 formerly open S02 castles"` and omitted multi-MB ledger storage (`L17`); unlinked `18` omitted TSV/log links. |
| [`c14_fide75_clock_safe_attack.md`](c14_fide75_clock_safe_attack.md) | `c6943e216ca63f2f12fc95e9a8ca2cb845959ecaf83a01b4b39e5bb62162983a` | `21da12888301c5facade41c7cc0d99ceea6bdbb9f527d730be59b35c50ca3f3d` | Unlinked `5` working-tree prior report links (`P2-10`, `P2-11`, `V9`, `F4`). |
| [`c15_independent_cleanroom_verifier.md`](c15_independent_cleanroom_verifier.md) *(baseline in `turn5_publish.log`)* | `a7675009b976781d9abb4eb9c365eb36c6bb7ee3ed051ebcc5af9ffb69debbbb` | `f6bceac8449eae853aa7623b1eb47e0aba6090d525832f16994a3035154c078d` | Clarified `"unpaired mates"` / `"unpaired checkmates"` on `C1`/`C2`/`C3`/`C6`/Turn 1 lines and updated Turn 1 to 4 reproduction note (`L96`). |
