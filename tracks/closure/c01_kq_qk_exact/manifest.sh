#!/bin/bash
set -eu
export LC_ALL=C LANG=C LC_CTYPE=C
cd "$(dirname "$0")"/out
shasum -a 256 mixed.bin Kq.bin Kq.tsv Qk.bin Qk.tsv castle_sources.tsv SCHEMA.md summary.tsv open.tsv recheck.tsv branches.tsv routes.tsv depth6-arrivals.tsv solved-depth3.tsv raw-edits.tsv raw-minus.tsv raw-results.tsv recount.tsv verify.log verify_branches.log integrity.log closure.log > SHA256SUMS
shasum -a 256 -c SHA256SUMS > checksum.log
cat checksum.log
