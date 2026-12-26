# C10 local and Linux runs

Run from this directory with a Python interpreter that has python-chess installed. No script provisions a host or transfers data. The Linux entry point builds with GCC and OpenMP, then runs all four checks and Python verification.

```sh
THREADS=4 bash run_shard4.sh
```

For a local build and separate checks use the following commands. Substitute the workspace virtual environment's Python if needed.

```sh
bash build_local.sh
out/solve --mode regress
out/solve --mode returns --threads 8
out/solve --mode boundary --threads 8
out/solve --mode shard --frame-lo 12657 --frame-hi 16874 --threads 6 --open-out out/open_shard4.tsv
../../../.venv/bin/python -u verify.py --mode all --workers 8
```

A shard run replaces the shard outputs. Use `verify.py --mode shard` to check just that run and pass the same `--open-out` if customized. The verifier returns nonzero for any unresolved roots. Special modes operate globally and ignore the frame range. Boundary mode includes the return mode's per-edge witnesses.

## Reading the output

- `frames.tsv` uses inclusive, original White-starter frame IDs. The mirrors needed for Black moves can lie outside this range. Progress messages count normalized scans. The five last columns partition the exits into two singles with a legal wait, home-pawn prepayment, cover hits, new seeds and opens. `status.json` gives totals. The doubled count uses rank and colour reflection across the two starters.
- Proof TSV rows use normalized White moves. The first two fields are the original frame ID and normalized starter, 0 for White or 1 for Black. Reflect the board, colours, turn and moves vertically for starter 1 to recover the original edge. `open_shard4.tsv` adds source, move and landing. `seeds.tsv` also gives the opposite base and legal suffix. `examples.tsv` prepends class and original path. Tags 0–11 are the solver classes. Tags 12–14 distinguish returns, king captures and rook captures.
- `returns.tsv` extends each edge with the two base and path pairs, then a cycle clearing a hypothetical raw field. Both histories include both pawn captures. `return_frames.tsv` and `returns.json` are the standalone totals.
- `boundary_frames.tsv` and `boundary.json` cover every frame. The fixed pawn ranks rule out legal EP for every double push. Middle and destination occupancy, knight checks and excluded parents determine the push mask. Each raw tag identifies its unique double-push parent. `dp.tsv` samples one push per nonempty frame and moving colour with raw and effective fields.
- For empty-field encounters, two distinct nonchecking knight or unit rook hops with empty destinations suffice to clear the hypothetical tag by reversing both hops. `raw.tsv` records every remaining ordinary merge, prefixed by cycle, delay or A+. Cycle bases include the raw tag, delayed pushes use an opposite cage base, and A+ records give the raw twin's parent. The verifier compares the entire A+ set with the A03 export and replays every immediate legal reply.
- `verified.json` records the combined independent checks. Python replays each seed, each return, the explicit raw records, and the sampled double pushes. It cross-checks the census with the A03 frame ledger. The billions of mask operations and cover propagation are performed in C++.

Proof bases rely on the inherited interior reachability characterization using cage membership, parity, single-check bound and the 930 excluded states with their mirrors. A bounded search miss never certifies nonreachability. Direct and commute memo entries are local to a worker's frame group. Both successes and misses include the exact source key, move, starter and search limits. These searches are independent of changes to the flood tables. All accepted seeds undergo legal replay before propagation.
