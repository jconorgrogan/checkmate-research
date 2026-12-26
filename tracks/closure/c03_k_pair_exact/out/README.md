# C3 Output Archive Note (`tracks/closure/c03_k_pair_exact/out/`)

`result.json`, `summary.tsv`, and `SHA256SUMS` in this directory are preserved byte-for-byte from the completed C3 fixed-mask `K`/`k` production run (matching their pinned digests in [`turn5_freeze.json`](../../c15_independent_cleanroom_verifier/turn5_freeze.json) and `SHA256SUMS`).

In `result.json`, the status strings `"incoming_castles": "C5/C6 pending"` and `"outgoing_castles": "C4 pending"` reflect C3's snapshot prior to downstream castling-exit completion. Both obligations were subsequently closed at `open = 0` and independently verified by `C15` (`PASS`):

- **Incoming two-bit castling exits (`C5` + `C6`):** All **`1,514,664,366`** legal exits paired (`open = 0`), with `0` prior-castle overlap across `C3`'s `K`/`k` exterior confirmed by `C15`'s exhaustive `18,943`-position reverse BFS ([`c05_kk_qq_castle_exits.md`](../../../../reports/closure/c05_kk_qq_castle_exits.md), [`c06_kq_qk_castle_exits.md`](../../../../reports/closure/c06_kq_qk_castle_exits.md), [`c15_independent_cleanroom_verifier.md`](../../../../reports/closure/c15_independent_cleanroom_verifier.md)).
- **Outgoing one-bit `K`/`k` castling exits (`C4`):** All **`821,441,947 / 821,441,947`** legal exits paired (`K`: `410,720,387`; `k`: `410,721,560`; `open = 0`; [`c04_k_pair_castle_exits.md`](../../../../reports/closure/c04_k_pair_castle_exits.md)).
