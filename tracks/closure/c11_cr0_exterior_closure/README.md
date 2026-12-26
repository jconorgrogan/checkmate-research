# C11 local closure

Run from this directory in the workspace. All generated files go here. S4 is read-only. Use a Python environment with python-chess and assertions enabled. No network, GPU or external scripts are needed.

```sh
export PYTHONDONTWRITEBYTECODE=1 TMPDIR="$PWD"
PY=../../../.venv/bin/python
sh build.sh c11_solver witnesses capture audit
"$PY" c11_verify.py
"$PY" tests.py
```

## Incoming shards

Supply actual paths for the four open and frame files. Run the pipeline sequentially in this directory. The sibling stats or status JSON and open file share the frame suffix. The aggregate command verifies the closures again. It refuses inconsistent frame, mirror, status or edge counts.

```sh
"$PY" c11_run.py /path/to/open_shard*.tsv
"$PY" c11_aggregate.py /path/to/frames_shard*.tsv
```

The default path uses C++ iterative deepening through depth 3, then exact Python reverse BFS for any misses, followed by exhaustive forward closure modulo shared positions for each proved negative. There is no resource guarantee for the exact search. An interrupted search leaves an incomplete result. The standalone C++ program exits 2 for unresolved records. Optional final argument is maximum commutation depth. The TSV reader accepts S4 id, starter, parent, UCI, landing, or three headerless fields FEN, UCI and starter in any order. Headers allow named columns in other orders. Starter 0 is White, 1 Black. The contract is a reachable cage parent and a legal first exit, in either orientation. The result appends opposite base, UCI line and method. Every record is retained. Output OPEN is an outstanding obligation unless the exact residual graph is checked.

## Reproduce the slice

The following overwrites the C11 local output. Do this only for a new run. The nine largest S4 jobs are the 729 frames with all four edge pawns advanced one square. Thread order may change row order and template selection. Standard library sorting can change discovery order. Assertions must remain on.

```sh
./capture 0 9 3 > capture.log
./audit 0 9 3 > audit.log
"$PY" c11_run.py out/open.tsv
"$PY" c11_aggregate.py out/slice.tsv
```

The first scan retains the original S4 bounded searches. The second replays the saved seeds, preloads each job's covers and rescans every placement. The initial collection used a final reference reader that assumed row order. Both drivers now index the reference by frame ID. The saved slice ledger comes from the rescan. local_batch.py and validate_local.py are for pipelining independent verification during collection. The aggregate path can check proofs.tsv directly without any batch intermediates.

The frame ledger is numerical evidence only. An unconditional theorem also requires the interior reachability and ancestor proofs and soundness of all upstream reductions. A missing frame or unclassified root leaves the global result null.
