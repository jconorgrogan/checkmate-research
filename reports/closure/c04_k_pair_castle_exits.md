# C04 · FINAL · K and k kingside castling exits

**821,441,947 / 821,441,947 Core and exterior O-O exits enter P₀.** The combined ledger has **0 open exits, 0 failed proofs, 0 immediate mates and 0 genuine vampires**. Each child is reachable from both full-rights starters. Any common legal continuation preserves pairing in the four-field state graph. There is no vampire subtree to trace.

| Clan | Previously paired Core | C4 Core residuals | Core total | C4 exterior | Combined paired |
|---|---:|---:|---:|---:|---:|
| K, cr = 1 | 410,678,767 | 1,718 | 410,680,485 | 39,902 | 410,720,387 |
| k, cr = 4 | 410,679,938 | 1,720 | 410,681,658 | 39,902 | 410,721,560 |
| **Total** | **821,358,705** | **3,438** | **821,362,143** | **79,804** | **821,441,947** |

**Evidence scope.** C4 independently replayed the complete dual games for the 83,242 Core residual and exterior rows. The other 821,358,705 Core exits rely on S2/C3’s positive census evidence. C3’s `summary.tsv` and `result.json` agree for both clans. Both Core eligibility counts match S2’s `core.tsv`. The C3 and S2 Core residual files agree as multisets. C3’s “C4 pending” label predates this result. These totals cover outgoing castles in the fixed-mask, no-prior-castle census. Incoming castles from larger masks are a separate question.

In normalized Core, O-O cannot check the Black king on e8 or d8. The rook on f1 and king on g1 do not attack it, and vacating e1 and h1 cannot expose a line to that king from a White slider. Reflection preserves this property. For exterior exits the verifier explicitly tested the children for mate.

## Exterior ledger and proof method

All **79,804** source IDs, native parent FENs and native target FENs are distinct. The normalized parents and targets are also distinct, with **0 duplicates** in each set. No normalized exterior target matches any of the 3,438 residual Core targets. Each ID is the zero-based index of a flagged record in C3’s 1,182,855-record `exterior.bin`. The binary audit verified the exact set, order, placement, turn and starter against the TSV.

The dedicated driver reads the five headerless columns of `../c03_k_pair_exact/out/exterior_castles.tsv` as ID, castling mask, UCI move, parent and target. It checks native `1/e1g1` or `4/e8g8`, applies the legal move to column 4 and checks column 5. The mask determines the normalized direct starter. Each line of `exterior_certificates.jsonl` preserves the 1-based row, ID, native mask, move and both native FENs. Its `white` and `black` strings give the full UCI games by normalized starting turn. For k, rank reflection and color exchange recover the native games and exchange the starters.

The direct history ends at the exact parent before O-O. The alternate game need only reach the same child. The C++ solver reverses legal exterior moves to a Core predecessor with a constructive history from the array. Its initial search budget of 300 yielded 74,018 pairs, 5,212 missing direct paths and 574 missing alternate paths. Retrying the missing direct paths at 7,000 yielded all 5,212 pairs. No 40,000-budget retry was needed.

| Alternate game | K | k | Total |
|---|---:|---:|---:|
| Circuit at the final placement | 39,590 | 39,592 | 79,182 |
| Circuit followed by two plies | 24 | 24 | 48 |
| Delayed king return | 288 | 286 | 574 |
| **Total** | **39,902** | **39,902** | **79,804** |

In an ordinary circuit, Black shuttles out and back three times while White plays `e1g1 g1h1 f1e1 e1g1 g1f1 h1g1`. The second `e1g1` moves the rook. For the 574 delayed returns, the driver searches earlier legal O-O opportunities on the direct path with budget 5,000. It inserts the remaining even-length direct suffix before the alternate game's final `h1g1`. This leaves the correct side to move and lets pieces occupy squares needed earlier for the shuttle. The field `inserted_plies` counts 4–38 intervening plies for delayed returns or 0–2 plies after an ordinary circuit.

### Verified exterior examples

The alternate endings below use normalized coordinates. Row numbers refer directly to the JSONL and TSV.

- **Row 236, ID 176019, K.** White-start 61 plies, Black-start 72. Black’s rook shuttles on h8 and g8.
  ```text
  h8g8 e1g1 g8h8 g1h1 h8g8 f1e1 g8h8 e1g1 h8g8 g1f1 g8h8 h1g1
  ```
- **Row 2,443, ID 632360, k.** White-start 89 plies, Black-start 84. The knight returns to b3 before the final capture.
  ```text
  b3d4 e1g1 d4b3 g1h1 b3d4 f1e1 d4b3 e1g1 b3d4 g1f1 d4b3 h1g1 a7a6 c2b3
  ```
  Both native games reach `Nrb2rk1/pp1ppppp/1p6/8/8/P7/1PPPPPPP/nRBQKBnR w - -`.
- **Row 1, ID 399, K.** White-start 57 plies, Black-start 72. Eight plies intervene before Kg1.
  ```text
  a8b8 e1g1 b8a8 g1h1 a8b8 f1e1 b8a8 e1g1 a8b8 g1f1 b8a8 h3f4 h7h6 f4d5 h8h7 d5b6 a8b8 b6a8 b7b6 h1g1
  ```
  Both games reach `NrbqkbN1/p1pppppr/1p5p/8/8/1n6/PPPPPPPP/nRBQ1RK1 b - -`.

## Independent exterior replay

`exterior_replay.py` imports no solver or generator. It checks every input and proof in order, including unique IDs and FENs, native and normalized castle legality, exact direct parents, both complete normalized games and both complete native games for every k row. Each ply is legal and yields a valid board. Every game starts from the full-rights orthodox array and ends at the expected four-field target with empty raw EP and no rights. The verifier checks the circuit, the ply bound, effective-EP repetition counts through the endpoint, insufficient material and checkmate. It executed 239,412 full games. The maximum length was 118 plies and the highest repetition count was two.

The first two and last five lines of `exterior_replay.log` follow. The intervening 79,804 lines contain one result per exit.

```text
python=3.12.7 chess=2.0.0 assertions=on
row status id cr strategy inserted_plies white_plies black_plies max_repetition
cr=1 loop0=39590 loop2=24 delayed=288 paired=39902
cr=4 loop0=39592 loop2=24 delayed=286 paired=39902
normalized_games=159608 normalized_plies=13102928 additional_native_k_games=79804 native_k_plies=6550882
max_plies=118 max_repetition=2 rows=79804 passed=79804 failures=0
PASS exterior paired=79804 open=0 failures=0 mates=0 genuine_vampires=0
```

## Reproduction and checksums

Run in `/Users/computer/checkmate-work/tracks/closure/c04_k_pair_castle_exits/`. The dedicated exterior driver uses the shared `solver.cpp` source. The build reads S2 headers in place. Apple Clang emitted one warning for unqualified `move` in S2’s read-only `frames.hpp`. The build completed successfully. The five-column driver is `exterior.py`. The older `exits.py` remains available for S2 and generic inputs.

Check the delivered files before rebuilding. The manifest covers the saved executables as well as the source, proofs, logs and report. A local rebuild may change binary metadata.

```sh
export LC_ALL=C
shasum -a 256 -c SHA256SUMS
P=/Users/computer/checkmate-work/.venv/bin/python3
sh build_exterior.sh
"$P" -B exterior.py
"$P" -B exterior_replay.py
"$P" -B reconcile.py
```

The generation and replay scripts verify the two prior in-memory SHA-256 values before publishing their outputs. The files matched exactly. The final accounting check printed

```text
distinct IDs, parents, targets, normalized parents, normalized targets 79804 79804 79804 79804 79804
C3 binary records 1182855 flagged O-O records matched 79804
cr core_previously_paired core_C4 core_total exterior_C4 combined
1 410678767 1718 410680485 39902 410720387
4 410679938 1720 410681658 39902 410721560
PASS Core + exterior 821441947 / 821441947 paired
```

C3’s seven manifest entries appear first below. S2’s `core.tsv` is byte-identical to C3’s. The last four lines are the C4 certificate and log hashes. The S2 residual hash appears in the Core replay section.

```text
77dc60543a353c580dc19c3908778935f29ff655b7b8a345d5105ea5964c75db exterior.bin
dedadf219f2837e0ba21645d653febf9302f8dce5d8d5339da65437bad882dcb exterior_castles.tsv
48edcaa77de9641563c3e8e0dc1f0a29cb73f276636874c495334a78626ffbb5 castle_open.tsv
ecb1cd76ba1dd09b1f49dcf65a8bccdc63d7f24258de15467ee31fbc7b164b55 core.tsv
803b05cdefe43e87db2d7bebc1cbe78fd8abe8df0f46b1b0a4a55e8f2c9e9598 status.tsv
55208b30a54d97f044520ac09255f9250a47fd635503a2a2c4b8bd3cf253bb7a summary.tsv
e9b44e53e8995cd54326e3767798c52df5a0445c635b966c62758d84c6c68ce0 result.json
f0c9a4f8139fd0be94b9c4359f1d06eb0a464210257046063f55d8ed7543cff7 certificates.jsonl
2d54b9df3a2ab238ffe886e843a93728dfbe06fda73e4c4a7c0bd9a2b546ecdc replay.log
990a7858a7f781cec35fa7a69f5a8c82f2a8a8b16735e5f719ea9599c2586197 exterior_certificates.jsonl
6de41c1b75f32422bfa06250596bba3836de4ebd0a565ffbf2250bd0c507ec64 exterior_replay.log
```

## Core residuals and state convention

S2’s headerless `out/castle_open.tsv` contains the normalized starter bit, the literal `core` and a four-field FEN. Both starters use the orthodox array, all four rights and no en passant square. Starter 0 is White to move at s₀. Starter 1 is Black to move at τ(s₀). The involution reflects ranks, swaps colors and changes the turn. Hence the starter-1 rows represent k after reflection. In normalized coordinates both groups use White to move with only K and play `e1g1`. Reflection gives `e8g8` with only k. Equality uses piece placement, side to move, castling rights and legal en passant, omitting clocks. Every target also has an empty raw EP square.

Each Core line of `certificates.jsonl` identifies the original 1-based row, normalized starter, parent, target, strategy, suffix length in plies, and full space-separated UCI games `white` and `black`, named by starting turn in normalized coordinates. Both games include S2’s 24-ply prefix of three eight-ply rook and knight loops removing Q, k and q while restoring the array and starting turn.

1. **Direct game.** Reverse search follows S2 Core predecessors of the listed starter, undoing quiet moves, pawn advances and captures. It connects the parent to the array with only K, then appends O-O. Cached paths terminate at the same array. The Core parity formula filters candidates. Only a complete legal path counts as evidence.
2. **Alternate game.** Model the castled target by temporarily putting the king and rook back on e1 and h1 while retaining **Black to move**. Search backwards in this auxiliary representation for an earlier Black-to-move position, leaving f1 and g1 clear. Trace that position from the other starter. The temporary representation is a search device and never enters a game by a null move.
3. **Finish.** Black shuttles a knight or rook out and back three times. White interleaves `e1g1 g1h1 f1e1 e1g1 g1f1 h1g1`. The second `e1g1` is a rook move. The 12 plies leave Black to move with White castled. Play the remaining two or four plies on the actual castled board. This postpones a blocking move or an attack on h1 until the circuit has finished. Full forward legality and target equality decide acceptance.

| Black shuttle | Two further plies | Four further plies | Total |
|---|---:|---:|---:|
| Knight | 2,442 | 120 | 2,562 |
| Rook | 876 | 0 | 876 |
| Total | 3,318 | 120 | 3,438 |

### Verified examples

The following are the final moves of the alternate games. The full games for both starters are on the indicated JSONL lines.

- **Row 1, k.** White-start game, 67 plies. Black can still shuttle from a8 before White occupies b6. The Black-start direct game ends in 54 plies.
  ```text
  a8b6 e1g1 b6a8 g1h1 a8b6 f1e1 b6a8 e1g1 a8b6 g1f1 b6a8 h1g1 a7a6 a4b6
  ```
  Both reach `nrbqkbrn/1ppppppp/pN4N1/8/8/8/PPPPPPPP/R1BQ1RK1 b - -`.
- **Row 107, k.** White-start game, 59 plies. Black delays Nf2, which would attack h1. The direct game takes 54 plies.
  ```text
  a8b8 e1g1 b8a8 g1h1 a8b8 f1e1 b8a8 e1g1 a8b8 g1f1 b8a8 h1g1 d1f2 c3d1
  ```
- **Row 1,126, K.** Black-start game, 68 plies. The four-ply finish includes two black pawn captures of White knights. The direct game takes 61 plies.
  ```text
  a8b6 e1g1 b6a8 g1h1 a8b6 f1e1 b6a8 e1g1 a8b6 g1f1 b6a8 h1g1 h7g6 a4b6 a7b6 b1a1
  ```

## Independent Core replay

Run from `/Users/computer/checkmate-work/tracks/closure/c04_k_pair_castle_exits/` with assertions enabled.

```sh
P=/Users/computer/checkmate-work/.venv/bin/python3
"$P" -u replay.py > replay.log
head -3 replay.log
tail -8 replay.log
```

The standalone script reads the source and certificates in lockstep, rejects duplicates, omissions and extra records, checks both castle orientations, and reconstructs both games from the two full-rights starts. It tests legality and board validity at every ply, checks the exact direct parent before castling, and verifies the alternate circuit, turn and target. It also replays both reflected games for every k row. Each game is shorter than 150 plies, with no fivefold repetition or insufficient-material termination before a move. The full log includes one result per row. The command output follows.

```text
python=3.12.7 chess=2.0.0 assertions=on
castle_open.tsv sha256 9532a0d2399a84e013a7f946c97898393011444102f7c194f7d1a3e2b8165af7
certificates.jsonl sha256 f0c9a4f8139fd0be94b9c4359f1d06eb0a464210257046063f55d8ed7543cff7
K suffix2=1658 suffix4=60 paired=1718
k suffix2=1660 suffix4=60 paired=1720
knight suffix2=2442 suffix4=120
rook suffix2=876 suffix4=0
unique_parents=3438 unique_targets=3438
normalized_games=6876 normalized_plies=456118 additional_mirrored_k_games=3440
rows=3438 paired=3438 open=0 failures=0
PASS all 3438 post-O-O targets paired; genuine vampires=0
```

## Working directory inventory

| File | Purpose |
|---|---|
| `solver.cpp` | Shared C++ history, circuit and exterior path solver |
| `build_exterior.sh`, `exterior_solver`, `exterior_build.log` | Exterior build, executable and compiler output |
| `exterior.py`, `exterior_generate.log` | C3 five-column driver, delayed-return search and generation counts |
| `exterior_certificates.jsonl` | 79,804 full exterior dual-game proofs |
| `exterior_replay.py`, `exterior_replay.log` | Independent python-chess replay and 79,804 row results |
| `reconcile.py`, `reconcile.log` | Input hashes, binary ledger audit and combined accounting |
| `build.sh`, `solver` | Original Core build and executable |
| `exits.py`, `ingest.log` | Earlier generic input driver and full S2 ingest check |
| `certificates.jsonl` | 3,438 full Core dual-game proofs |
| `replay.py`, `replay.log` | Independent Core replay and per-row outcomes |
| `smoke.py`, `sample.log` | Format tests and the intentional budget-miss control |
| `SHA256SUMS` | Checksums for the evidence files and final report |

The session runner owns `astra_turn{1,2,3}.md`, `astra_turn{1,2,3}.stdout.log` and `prompt_turn{1,2}.txt`. They are outside the evidence manifest. The authoritative report is `reports/closure/c04_k_pair_castle_exits.md` under the work root.
