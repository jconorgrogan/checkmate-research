# Reproducing C11's full audit

Use the C11 directory as the working directory. The synchronized inputs in `pod_b_shards/` are read-only. The full run is authoritative for frame ownership. The four partial ledgers mix physical and normalized BTM columns. The generic aggregate command is for the C7 full schema. Use pod_ledger.py for these four heterogeneous shards.

The following reruns overwrite generated C11 evidence. Commands are local to the supplied Apple arm64 workspace with Apple Clang, Homebrew libomp and the existing Python environment. No remote operations are needed.

```sh
set -eu
export PYTHONDONTWRITEBYTECODE=1 TMPDIR="$PWD"
PY=../../../.venv/bin/python
sh build.sh c11_solver witnesses
./c11_solver pod_b_shards/c07/out/open_full.tsv proofs_full.tsv
"$PY" c11_verify.py pod_b_shards/c07/out/open_full.tsv proofs_full.tsv
"$PY" pod_ledger.py >turn2/ledger.json
bash turn2/bfs.sh >turn2/interior.log
bash turn2/run.sh >turn2/rescan.log
bash turn2/probe.sh >turn2/probe.log
awk '$1==9910 && $2==0 && $4=="e5f7" {print;exit}' turn2/census/mateExamples.tsv >turn2/mate.tsv
./c11_solver turn2/mate.tsv turn2/mate.proofs
"$PY" pod_replay.py >turn2/replay.log
"$PY" audit_seeds.py 0 60000
"$PY" audit_seeds.py 60000 120000
"$PY" audit_seeds.py 120000 180000
"$PY" stream_seeds.py 0 2
"$PY" stream_seeds.py 1 2
"$PY" pod_ledger.py --local >turn2/verified_ledger.json
"$PY" pod_finish.py >turn2/result.json
```

The original mate fixture is frame 9910, normalized starter 0 and e5f7. For a rerun, keep the original fixture or select this exact row from the rescan. The order of output from different worker threads is unspecified. The original capture used disjoint intervals for the first 180,000 rows and alternating blocks of 10,000 rows thereafter, read concurrently while the census was running. Both streaming workers reported end index 468453. The same commands work on the completed files.

The probe driver imports the unmodified C7, C9 and C10 solvers separately under a renamed main and calls their constructors on the eight C7 full-run inputs. The instrumented rescan reads C7 source and emits a local derivative with extra assertions and counters. The independent P2-12 interior BFS uses equivalent Clang atomic operations in place of std::atomic_ref, which is unavailable here. The [physical ledger](closed_frames.tsv) uses White-start frame IDs. In census/physical.tsv the stored pair is the normalized scan ID and starter. For starter 1, look up the mirror ID in ownership.tsv to recover the physical frame.

The raw per-interval seed results are seeds_0.json, seeds_60000.json, seeds_120000.json, stream0.json and stream1.json. An assertion failure, interruption or missing input invalidates the affected run. All scripts require assertions enabled.
