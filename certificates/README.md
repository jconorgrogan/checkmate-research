# Machine-Synthesized 8×8 FIDE Fortress Certificates (`P2-15` + `A09`)

This directory contains all **6** compact, independently third-party dual-engine verified 8×8 chess fortress certificates (`5`, `8`, `9`, and `10` pieces, extending beyond 7-piece and 8-piece Syzygy tablebases), together with their `SHA256SUMS` and zero-tablebase verifiers.

## Scope & Honest Semantics

Each certificate is a finite closed defensive policy `(S_WTM, S_BTM, pi_B)` from explicit White-to-move seed positions proving **one-sided non-loss against White's checkmating objective**: for every reachable White-to-move state in `S_WTM` and every legal White move, the child is either an atomic safe exit (`WhiteBareKing`, `Stalemate`, or `WhiteCheckmated`) or in `S_BTM`, where the selected legal Black reply `pi_B[s]` returns to `S_WTM` or an atomic safe exit.

- Proves Black cannot be checkmated from the listed seeds under clock-free legal play, and (by the monotonicity theorem in [`Checkmate/InvariantDefense.lean`](../lean-checkmate/Checkmate/InvariantDefense.lean#L1131)) also cannot be checkmated under mandatory quiet-clock / repetition cutoffs.
- Does **not** prove an exact reciprocal draw evaluation (it does not prove Black cannot force a win), does **not** evaluate other placements of the same material, and is **not** instantiated inside Lean 4 (Lean verifies the abstract soundness theorem and a 7-state finite control with a non-vacuous 2-ply blunder witness).

## Certified Artifacts (`142,419` states · `856,038` certified transitions · `2,364,051` transcript records · `0` leaks)

| ID | File | Material (White vs Black) | White Balance | Compressed Size | Seeds | Stored States (`WTM + BTM`) | Certified Transitions | Atomic Exits | Signature-Space Ratio | Source |
|---|---|---|---:|---:|---:|---:|---:|---|---:|---|
| `5f` | [`cert_5p_kq_krp_f7.json.gz`](cert_5p_kq_krp_f7.json.gz) | `KQ` vs `KRP` (`f7`) | `+3` | 53.3 KiB | 3 | 14,110 (`3,602 + 10,508`) | 94,935 | 2,977 bare W king | `9.73 × 10⁴×` | `P2-15` / `A09` |
| `5g` | [`cert_5p_kq_krp_g7.json.gz`](cert_5p_kq_krp_g7.json.gz) | `KQ` vs `KRP` (`g7`) | `+3` | 102.7 KiB | 4 | 27,610 (`7,469 + 20,141`) | 198,563 | 5,344 bare W king | `4.97 × 10⁴×` | `P2-15` / `A09` |
| `8R` | [`cert_8p_kqph5_kr3p.json.gz`](cert_8p_kqph5_kr3p.json.gz) | `KQP` vs `KR3P` (beyond 7p Syzygy) | `+2` | 234.8 KiB | 4 | 59,174 (`15,990 + 43,184`) | 329,214 | 1,010 bare, 25 stale, 25 W mate | `3.08 × 10⁸×` | `P2-15` / `A09` |
| `9R` | [`cert_9p_kqph5_kr4p.json.gz`](cert_9p_kqph5_kr4p.json.gz) | `KQP` vs `KR4P` (beyond 8p Syzygy) | `+1` | 94.7 KiB | 2 | 23,411 (`7,347 + 16,064`) | 125,648 | 1,099 bare, 18 stale | `7.99 × 10⁹×` | `P2-15` / `A09` |
| `10R` | [`cert_10p_chain.json.gz`](cert_10p_chain.json.gz) | `KQP` vs `KR5P` (`d6,e7,f6,g7,h6`, beyond 8p Syzygy) | `0` | 50.8 KiB | 1 | 11,892 (`4,378 + 7,514`) | 66,699 | 932 bare, 3 stale | `1.26 × 10¹¹×` | **New (`A09`)** |
| `9B` | [`cert_9p_ocb.json.gz`](cert_9p_ocb.json.gz) | `KB3P` vs `KB2P` (opposite-colored bishops, beyond 8p Syzygy) | `+1` | 28.4 KiB | 1 | 6,222 (`2,824 + 3,398`) | 40,979 | **0 exits (pure perpetual closed loop)** | `6.01 × 10¹⁰×` (`1.53 × 10¹⁰×` fixed complex) | **New (`A09`)** |

See [`reports/phase3/a09_astra_fortress_third_party_audit.md`](../reports/phase3/a09_astra_fortress_third_party_audit.md) for the complete dual-engine (`astra_independent_verifier.cpp` + `python-chess 2.1.0`) transcript audit, exact SHA-256 digests (`0` record differences, `0` counter differences across all `2,364,051` records and `1,589` counters), and Lean Part 8 audit.

## Independent Verification Commands

```bash
cd certificates

# 1. Verify exact SHA-256 digests of all 6 compressed certificates
shasum -a 256 -c SHA256SUMS

# 2. Verify any single certificate with python-chess (strictly without -O)
python3 verify_fortress_cert.py cert_10p_chain.json.gz
python3 verify_fortress_cert.py cert_9p_ocb.json.gz

# 3. Compile and run A09's standalone third-party C++20 verifier (gzip-decompressed JSON)
g++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror astra_independent_verifier.cpp -o astra_verifier
gzip -dkc cert_10p_chain.json.gz > /tmp/cert_10p_chain.json
./astra_verifier --single /tmp/cert_10p_chain.json /tmp/out_10p
```
