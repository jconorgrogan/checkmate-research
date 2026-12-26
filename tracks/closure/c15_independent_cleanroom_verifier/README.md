# C15 verifier

Run from this directory with the workspace interpreter. Every mode is local. The native adapters read data files only.

```sh
P=/Users/computer/checkmate-work/.venv/bin/python
"$P" -B -m unittest -v test_verify_closure_master
"$P" -B foundations.py evidence
"$P" -B kk_ledger.py
"$P" -B foundations.py
"$P" -B c04_replay.py
"$P" -B c05_replay.py
"$P" -B c11_inventory.py
"$P" -B c13_probe.py
"$P" -B reconcile_full.py
"$P" -B shard_snapshot.py
"$P" -B verify_closure_master.py discover
"$P" -B verify_closure_master.py anchors
"$P" -B verify_closure_master.py lean-smoke
"$P" -B verify_closure_master.py frames ../c07*/out/frames_shard1.tsv ../c08*/out/frames.tsv ../c09*/out/frames.tsv ../c10*/out/frames.tsv
"$P" -B verify_closure_master.py manifest
```

The two partition commands answer different questions. `shard_snapshot.py` checks the original shard files, including C07's normalized first shard. `reconcile_full.py` uses the literal first band from C07's separate full run, validates normalized seed attribution and writes literal_partition.tsv under C15. `c13_probe.py` independently rebuilds the reported standalone Lean package against the baseline, using the verbatim signature and axiom blocks in the existing C13 report. The designated integrated target remains separate.

The archived foundation checks permit only the explicitly diagnosed checkpoint damage described in the report. A zero exit in those modes means the observations reproduced. The C08 default checks seed structure and counts. Use `foundations.py c8` to replay every supplied seed suffix as well. `verify_closure_master.py foundations` includes that longer replay and the Kk binary scan. Discovery lists files and flags absent reports and inputs. Strict validation is separate. A blocked partition, malformed full certificate, absent manifest, or incomplete inventory returns nonzero.

## Strict input contract

These are C15 interchange records for use when exact evidence becomes available. No producer is presumed to emit them. Preserve the source coordinates and every occurrence. Never fill in an absent EP column. Do not extrapolate a sample, accept a negative search as a proof, or claim coverage from this format alone.

* A file reference is a JSON object with `path` relative to the workspace and `sha256` as lowercase hex. A reviewer must independently fix each inventory and count before comparing it to proofs. Pin the input and the conversion evidence. Hash matching alone does not establish exhaustiveness.
* Use UTF-8 JSON Lines with a final newline, unique JSON keys and exact fields. Each dual game has `kind` (paired, exit or mate), `target`, `W` and `B`. Each starter contains `start`, `moves` and `tau`. The last two are space-separated UCI lists. Each supplied tau line must mirror its own game ply by ply. Both original games must reach the same four-field key. `games FILE...` checks such files directly.
* A strict local manifest.json in C15 has exactly seven sections. `reports` maps c01 through c14 to file references. `games` maps c01 through c11 to nonempty arrays of objects containing `file` (a reference) and `count`. `frames` maps string keys 7 through 10 to references to native frame tables. The two supported headers are FRAME and MIRRORED in the master script.
* `graph` contains `inventory`, `proofs` (both references) and independently fixed `counts` keyed by A, B1 and B2. Each inventory row has a consecutive integer `id` starting at 1, `branch`, `anchor`, `flag`, `source`, `move` and `target`. Anchors are S2/N, S3/N and S3node/N for 1-based file row N. Use the original flag string. Use an empty anchor for additional obligations. Only S3node rows take an empty move and identical source and target. Proof rows have `id` and `witness` (paired dual game). Branch A uses a zero-right exit, B1 a two-right castle and B2 a singleton castle. The flagged game must use the exact edge. A and B2 also require a prefix executable with all rights removed. A non-pairing classification, such as a proved exclusion, still requires separate independent review and is blocked here.
* `roots` and `boundary` each contain file references `inventory` and `proofs`. The former file is a headerless TSV of frame, starter (0 for White), parent, UCI and destination. The latter is one dual exit per line with an additional consecutive 1-based `id`. Roots retain S4 occurrences. Full boundary records are sorted by numeric frame, literal White-start source key, UCI. Each edge is reflected during replay. Full mode is an explicit evidence checker with linear replay cost. It cannot turn summary counters into billions of histories. A compressed proof would require a checked expansion or a separate proof of propagation and base reachability.
* `lean` has file references `source` and `report` plus `signatures`, a map of qualified theorem names to independently reviewed exact Lean pretty-printed signatures. A verbatim fenced lean-signature block in the pinned report is machine checked for each. `lean` runs this check separately. If prose lacks that exact block, withhold automatic agreement and review the statement, definitions, hypotheses, dependencies and scope manually. Check all claimed theorems. A selected theorem cannot certify omitted claims.
* Lean verification uses a disposable tree under C15, the installed 4.37.1 toolchain and a dependency-free Lake configuration. It rebuilds the module, invokes lake env lean and checks fresh probes. The smoke test requires no C13 files.

## Turn 2 and Turn 3 local reproduction

Use the workspace interpreter from the C15 directory. The runner stops on the first failing subprocess. It writes only C15 logs, the constructed C6 paired games and a snapshot of selected inputs, scripts and results. A complete run includes the large seed and Kk replays and the isolated Lean rebuild.

```sh
cd /Users/computer/checkmate-work/tracks/closure/c15_independent_cleanroom_verifier
/Users/computer/checkmate-work/.venv/bin/python -B rerun_interim.py
```

For individual checks, append one or more of the names below to the command. The optional snapshot step records the current on-disk state. It does not validate stale logs. The initial snapshot was collected after running each adapter and reviewing its output. Historical names and status text in earlier notes describe the input versions of those turns.

| Step | Checks |
|---|---|
| mixed_sources | Every C1 binary and TSV sparse record, incoming move, legal castles, C6 baseline and delta, EP and move counts |
| mixed_closure | C1 masks, A7 games, rechecks, supplemental branches, raw dash and counts |
| mixed_castles | C6 certificate suffixes, mirror moves, probe separation and totals |
| mixed_raw | C6 manifest, raw arithmetic, nondense doubles and raw reply census |
| post_roots | Constructs full C6 root pairs, writes post_root_games.tsv |
| queenside, handoff | C2 fixed masks, cross-platform comparison, A7 cells, C1 and C6 frontier links |
| branch_a, branch_games | C7 full, physical, C8–10 and C11 census, every crossing, proof and repair checks |
| turn2_seeds, turn2_boundary, turn2_dp | Seed and cage tests, sealed returns, DP enumeration and raw witnesses |
| turn2_kk, turn2_mates, turn2_clocks | C5, C12 and C14 replays |
| c13_probe, tests | Lean rebuild and 45 unittests |
| snapshot | SHA-256, modification times and sizes of selected files |

The adapters are reconstructed from the C15 Turn 2 analysis and new Turn 3 checks. They depend only on C15 helpers, the installed Python and Lean tools and producer evidence. The C6 manifest check hashes other tracks' files as data without importing or executing their helpers. The post table, underlying reachability searches and negative proofs are not regenerated by these scripts. A zero exit code from the runner records only these checks.

## Turn 4

Run locally in C15. Use the workspace interpreter. The prior-history check depends on the full binary and index join in turn4_k. The supplement checks the resulting Lean snapshot. A nonzero exit means the corresponding run is incomplete or the evidence changed.

```sh
set -e
P=/Users/computer/checkmate-work/.venv/bin/python
export TMPDIR="$PWD"
"$P" -B -m unittest -v test_verify_closure_master >turn4_tests.log 2>&1
"$P" -B -u queenside.py >turn4_q_replay.log 2>&1
for name in turn4_counts turn4_k turn4_prior turn4_duals turn4_lean turn4_supplement
do
    "$P" -B -u "$name.py" >"$name.log" 2>&1
done
```

The Lake subprocess works from a fresh temporary copy below this directory. C4 metadata is in literal colors while both game strings are normalized. The files in turn4_development record superseded diagnostic runs, including the initial literal-color replay error and abandoned reverse-search prototypes. Only the completed logs in this directory are used in the Turn 4 section.
