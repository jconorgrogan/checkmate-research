# Closure Track Source, Verifier, Summary-Ledger & SHA-256 Audit Archive (`C1` to `C15`)

This directory is a **source, verifier, summary-ledger, and SHA-256 audit archive** containing the C++20 engines, Python verification scripts, schema notes, summary ledgers, reconciliation logs, and `SHA256SUMS` manifests for all 15 closure tracks (`C1` to `C15`) audited under `C15` Gate 1 to 4 `PASS` (Hybrid Computer-Assisted Proof Trust Model).

## Reproducibility Scope (Standalone Checkout vs. Omitted Binary Archive)

- **Directly runnable standalone inside this GitHub checkout:**
  1. Unified Lean `4.37.1` build + `AxiomCheck.lean` & `AxiomCheckC13.lean` (`61` jobs, `1,302` axiom checks, `34/34` Lean project inputs (`31` source files + `3` configuration files) present & matching in [`lean-checkmate/`](../../lean-checkmate/)).
  2. `C15` clean-room verifier unit-test suite (`45/45` hostile self-tests in [`c15_independent_cleanroom_verifier/test_verify_closure_master.py`](c15_independent_cleanroom_verifier/test_verify_closure_master.py)).
  3. [`data/verify_master_csv.py`](../../data/verify_master_csv.py) (exact arithmetic & table consistency).
  4. All `6` beyond-Syzygy fortress certificates + `SHA256SUMS` + [`certificates/verify_fortress_cert.py`](../../certificates/verify_fortress_cert.py) (`142,419` states / `856,038` transitions).
  5. [`clean-room/test_perft.cpp`](../../clean-room/test_perft.cpp) (standard chess C++20 perft + FIDE edge cases).
  6. [`data/phase3/a08_chess960_484_summary.tsv`](../../data/phase3/a08_chess960_484_summary.tsv) (`408` even + `76` odd restricted-cage summary) & `108` Chess960 Class-S return witnesses ([`chess960_witnesses.txt`](../universal_wb/p4_vampire_and_960/chess960_witnesses.txt)).
  7. `C7`'s `8` repaired no-castling boundary exits ([`open_full_witnesses.tsv`](c07_cr0_engine_and_shard1/out/open_full_witnesses.tsv)) & `C12`'s `29` displayed appendix witness pairs ([`reports/closure/c12_hostile_board_only_hunter.md`](../../reports/closure/c12_hostile_board_only_hunter.md)).
- **Omitted from Git for repository size (archived by SHA-256):** Multi-gigabyte binary state tables, full witness dumps, multi-megabyte certificate logs, and Phase 5 intermediate inputs (`mixed.bin`, `exterior.bin`, `post.bin`, `Kq.bin`, `Qk.bin`, `seeds_full.tsv`, `exterior_certificates.jsonl`, `exterior_replay.log`, `S2pairs.tsv`, `A4pairs.tsv`, etc.) are omitted from Git to keep the repository lightweight. Consequently, not every omitted binary or downstream table can be regenerated end-to-end purely from files inside this GitHub checkout alone; instead, their exact SHA-256 digests are archived in the per-track `SHA256SUMS` manifests, [`evidence.json`](c15_independent_cleanroom_verifier/evidence.json), [`turn5_freeze.json`](c15_independent_cleanroom_verifier/turn5_freeze.json), and [`reports/closure/c15_independent_cleanroom_verifier.md`](../../reports/closure/c15_independent_cleanroom_verifier.md).

## Directory Index

- [`c01_kq_qk_exact/`](c01_kq_qk_exact/): `Kq` & `Qk` exact Buchanan clan solver, branch certifier, raw-FEN counter, schema, summary ledger, and `SHA256SUMS`.
- [`c02_q_pair_exact/`](c02_q_pair_exact/): `Q` & `q` exact fixed-mask and queenside castling-exit solver, promotion replay checker, and cross-platform comparison tools.
- [`c03_k_pair_exact/`](c03_k_pair_exact/): `K` & `k` exact fixed-mask solver, exterior scanner, summary ledger, `result.json`, and `SHA256SUMS`.
- [`c04_k_pair_castle_exits/`](c04_k_pair_castle_exits/): `K` & `k` castling-exit pairer (`821,441,947` exits), exterior replay verifier, `reconcile.log`, and `SHA256SUMS`.
- [`c05_kk_qq_castle_exits/`](c05_kk_qq_castle_exits/): `Kk` & `Qq` castling-exit pairer (`1,030,310,371` exits), repair loop, and `python-chess` replay scripts.
- [`c06_kq_qk_castle_exits/`](c06_kq_qk_castle_exits/): `Kq` & `Qk` castling-exit pairer (`484,353,995` effective exits incl. `104` long castles), summary totals, `reconcile.log`, and `SHA256SUMS`.
- [`c07_cr0_engine_and_shard1/`](c07_cr0_engine_and_shard1/): No-castling (`cr = 0`) C++20 boundary solver, physical Shard 1 (`0` to `4,218`), unified `16,875`-frame reconciliation, `open_full.tsv`, and `open_full_witnesses.tsv`.
- [`c08_cr0_shard2/`](c08_cr0_shard2/): No-castling (`cr = 0`) Shard 2 (`4,219` to `8,437`) solver and verifier.
- [`c09_cr0_shard3/`](c09_cr0_shard3/): No-castling (`cr = 0`) Shard 3 (`8,438` to `12,656`) solver and verifier.
- [`c10_cr0_shard4_and_returns/`](c10_cr0_shard4_and_returns/): No-castling (`cr = 0`) Shard 4 (`12,657` to `16,874`) solver, sealed-return (`70,500`) and double-push (`10,120,119,148`) boundary verifier.
- [`c11_cr0_exterior_closure/`](c11_cr0_exterior_closure/): Global no-castling (`cr = 0`) exterior aggregator, checkmate census, and `8/8` unified repair witnesses.
- [`c12_hostile_board_only_hunter/`](c12_hostile_board_only_hunter/): Hostile board-only checkmate hunter (`45,025` distinct adversarial mating boards, `0` board-only checkmate vampires), inverse-layer auditor, and `SHA256SUMS`.
- [`c13_lean_board_only_master/`](c13_lean_board_only_master/): Standalone C13 Lean audit script (`verify.py`); the integrated Lean `4.37.1` sources live in [`lean-checkmate/`](../../lean-checkmate/).
- [`c14_fide75_clock_safe_attack/`](c14_fide75_clock_safe_attack/): Official FIDE 2023 75-move quiet-clock & fivefold-repetition analysis (`opening.py`, `extend.py`, `captures.py`, `forced.py`, `stress.py`).
- [`c15_independent_cleanroom_verifier/`](c15_independent_cleanroom_verifier/): Independent clean-room referee suite (`verify_closure_master.py`, `45/45` hostile self-tests in `test_verify_closure_master.py`, `turn4_prior.py` exhaustive `18,943`-position reverse-BFS prior-castle exclusion, Turn 4 & Turn 5 verification scripts, and complete audit logs including `turn5_score.log` and `turn5_tests.log`). Note: `turn5_publish.py` is a historical workspace assembly script referencing the four standalone fragment markdowns already assembled into [`reports/closure/c15_independent_cleanroom_verifier.md`](../../reports/closure/c15_independent_cleanroom_verifier.md).

## Quick Clean-Room Self-Test (`C15`)

Requires `pip install chess==2.0.0`. From the repository root (subshell preserves your working directory):

```bash
(cd tracks/closure/c15_independent_cleanroom_verifier && python3 -B -m unittest -v test_verify_closure_master)
```

Full narratives, gate decisions, and pinned SHA-256 digests are indexed in [`reports/closure/README.md`](../../reports/closure/README.md), and the full pre-publication vs. published SHA-256 reconciliation is documented in [`reports/closure/PUBLICATION_DIGESTS.md`](../../reports/closure/PUBLICATION_DIGESTS.md).
