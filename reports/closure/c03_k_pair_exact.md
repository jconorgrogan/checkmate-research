# C3 · K and k fixed-mask closure

> Publication Context (Dec 26, 2026): The downstream C4/C5/C6 castling-exit obligations marked "pending" when C3 finished were subsequently completed at open = 0 and verified by C15 (PASS). See [c04_k_pair_castle_exits.md](c04_k_pair_castle_exits.md), [c05_kk_qq_castle_exits.md](c05_kk_qq_castle_exits.md), [c06_kq_qk_castle_exits.md](c06_kq_qk_castle_exits.md), and [c15_independent_cleanroom_verifier.md](c15_independent_cleanroom_verifier.md).

**26 December 2026 · Final production report · Gates 1–4 pass for the no-prior-castle census.**

The two White-start-only sets contain **5,102,377,174 legal-effective-EP keys** in total. Each set has even cardinality. The full run has **zero open census queries, zero pending census work, zero unpaired checkmates and zero EP twin flags**. These statements cover Core and the entire retained exterior. Full-standard parity and the raw-FEN total remain undetermined by C3.

| No prior opposing castle | Core | Exterior | White to move | Black to move | Total | Total mod 2 |
|---|---:|---:|---:|---:|---:|---:|
| K, cr = 1 | 2,550,596,723 | 591,499 | 1,256,214,871 | 1,294,973,351 | 2,551,188,222 | 0 |
| k, cr = 4 | 2,550,597,596 | 591,356 | 1,294,969,076 | 1,256,219,876 | 2,551,188,952 | 0 |
| **Disjoint union** | **5,101,194,319** | **1,182,855** | **2,551,183,947** | **2,551,193,227** | **5,102,377,174** | **0** |

[Production directory](../../tracks/closure/c03_k_pair_exact/out/) · [Manifest](../../tracks/closure/c03_k_pair_exact/out/SHA256SUMS) · Solver log (`out/solve.log`, archived by SHA-256) · Pod replay (`out/verify.log`, archived by SHA-256) · Local replay (`verify_local.log`, archived by SHA-256) · Independent audit (`audit_c3.log`, archived by SHA-256)

## Gate 1 · Projection and proof scope — PASS

For each exact rights mask \(m\), let \(R^0_{W,m}\) and \(R^0_{B,m}\) be the keys reached from the orthodox array by the two starting turns without prior opposing castling. Write \(U_m^0=R^0_{W,m}\setminus R^0_{B,m}\), where the superscript means **no-prior-castle**. Without the superscript, histories may include prior opposing castling. The census concerns a difference of reachability sets. A key reachable from both starters contributes zero to that difference. W and B in the tables denote the **turn at the endpoint**.

The graph uses placement, turn, exact rights and legal effective en passant (\(V_{leg}\)). It ignores clocks, repetition and automatic draw stops. For K, retaining the right forces the White king and original h1 rook to stay home. White cannot have castled. When Black has never castled, deleting all surplus rights from the outset preserves every move. Conversely, for each deleted right a knight leaves, the rook moves inward and returns, and the knight returns. Four interleaved opposing knight moves restore the array and turn with empty EP. The replay covers all 16 masks for each starter. The same argument applies to k with colors reversed.

The solver normalizes to K. Rank reflection (square XOR 56), color exchange and turn reversal take the Black-start-only K slice to White-start-only k. The starter bit \(s=0\) means K and \(s=1\) means k after reflection. With normalized turn 0 for White and 1 for Black, the actual endpoint turn is normalized turn XOR \(s\). The two masks are disjoint. No equality of their counts is assumed.

**Why the restriction matters.** From the full White start, `g1f3 g8f6 b1c3 e7e6 a1b1 f8e7 b1a1 e8g8` ends with K. The last move requires k. Stripping k before play invalidates that move. This illustrates the missing histories without asserting that the endpoint is a new singleton. C3 establishes \(|U_K^{\text{no-prior-castle}}|\) and \(|U_k^{\text{no-prior-castle}}|\). It leaves \(|U_K|\) and \(|U_k|\) to the incoming reconciliation in Gate 4. Outgoing O-O removes the last right and is a distinct obligation in the zero-right graph.

### Why the fixed-mask search closes

The v1 run uses the frame definitions in `S02_METHOD.md` and the search rules in `METHOD.md`. Core orders material loss before pawn advance and saturates quiet predecessors. The starter parity restriction bounds the reachable bits. Each asserted positive bit requires a seed or path. The H4/H5 increment is included once. Core check and castling tests use the actual king square and Core attack restrictions.

The solver scans each first-exit frame. A missing second bit there only identifies a candidate. A retained singleton must have a reachable direct Core exit or a retained predecessor, because a paired position allows the same legal suffix from either starter. Reverse classification tests the missing starter, including reversals of captures, promotions and coupled EP. Shortcuts establish positive paths only. A bounded failure triggers retry, with a final serial search at the logged maximum cap. An incomplete final search writes a gap and prevents verification. The expansion queue follows all legal mask-preserving moves from certified singles, tests returned Core and known opposite-starter membership, and deduplicates exact keys. The final queue and pending batch are empty.

## Gate 2 · Counts and parity — PASS

The four blocks below reproduce the production files verbatim. The JSON preserves Pod A's library version and downstream status at issue time.

### `out/core.tsv`

```tsv
cr	v4_W	v4_B	v4_T	patch_W	patch_B	patch_T	core_W	core_B	core_T	castles	easy	mates	double_W	double_B
1	1255017814	1293615115	2548632929	928311	1035483	1963794	1255946125	1294650598	2550596723	410680485	397863490	0	6367295308	5830605265
4	1293610983	1255022867	2548633850	1035467	928279	1963746	1294646450	1255951146	2550597596	410681658	397864385	0	5830627032	6367269996
```

### `out/status.tsv`

```tsv
mode	layers	jobs	products	singles	direct	edges	filtered	duplicates	queries	paired	retries	detours	visits	expanded	depth	open	hard	mates	twins	peak_KiB
full	66	178736	190576070340	4257016	1921732	23659569	776007	6445607	18359687	17176832	8670	4	1299184695	1182855	4	0	0	0	0	11788120
```

### `out/summary.tsv`

```tsv
cr	core_W	core_B	ext_W	ext_B	W	B	T	core_castles	ext_castles	core_paired	core_castle_open	mates	open	hard	active_ep_both	twin_flags_both
1	1255946125	1294650598	268746	322753	1256214871	1294973351	2551188222	410680485	39902	410678767	1718	0	0	0	0	0
4	1294646450	1255951146	322626	268730	1294969076	1256219876	2551188952	410681658	39902	410679938	1720	0	0	0	0	0
```

### `out/result.json`

```json
{
  "chess": "2.1.0",
  "fixed_mask_closed": true,
  "no_prior_castle": {
    "1": {
      "cr": 1,
      "core_W": 1255946125,
      "core_B": 1294650598,
      "ext_W": 268746,
      "ext_B": 322753,
      "W": 1256214871,
      "B": 1294973351,
      "T": 2551188222,
      "core_castles": 410680485,
      "ext_castles": 39902,
      "core_paired": 410678767,
      "core_castle_open": 1718,
      "mates": 0,
      "open": 0,
      "hard": 0,
      "active_ep_both": 0,
      "twin_flags_both": 0
    },
    "4": {
      "cr": 4,
      "core_W": 1294646450,
      "core_B": 1255951146,
      "ext_W": 322626,
      "ext_B": 268730,
      "W": 1294969076,
      "B": 1256219876,
      "T": 2551188952,
      "core_castles": 410681658,
      "ext_castles": 39902,
      "core_paired": 410679938,
      "core_castle_open": 1720,
      "mates": 0,
      "open": 0,
      "hard": 0,
      "active_ep_both": 0,
      "twin_flags_both": 0
    }
  },
  "fixed_mask_pair_parity": 0,
  "incoming_castles": "C5/C6 pending",
  "outgoing_castles": "C4 pending",
  "full_standard_parity": null,
  "raw_total": null,
  "status": {
    "layers": 66,
    "jobs": 178736,
    "products": 190576070340,
    "singles": 4257016,
    "direct": 1921732,
    "edges": 23659569,
    "filtered": 776007,
    "duplicates": 6445607,
    "queries": 18359687,
    "paired": 17176832,
    "retries": 8670,
    "detours": 4,
    "visits": 1299184695,
    "expanded": 1182855,
    "depth": 4,
    "open": 0,
    "hard": 0,
    "mates": 0,
    "twins": 0,
    "peak_KiB": 11788120
  },
  "mirror_checks": 80342,
  "replayed_castles": {
    "wait": 6,
    "knight": 6,
    "retro": 6
  },
  "replayed_walks": {
    "bridge": 375,
    "excursion": 315,
    "triangle": 334,
    "king": 275
  }
}
```

### Arithmetic and search accounting

For each mask and each W, B and T column, v4 plus patch equals Core. The two turn counts sum to T in each stratum. The Core turn sums are 2,550,592,575 W and 2,550,601,744 B. The exterior adds 591,372 W and 591,483 B. Core and exterior are both odd in aggregate. For K, odd Core plus odd exterior is even. For k, both components are even.

\[
W+B=2{,}551{,}183{,}947+2{,}551{,}193{,}227=5{,}102{,}377{,}174.
\]
\[
(|U_K^{\text{no-prior-castle}}|+|U_k^{\text{no-prior-castle}}|)\bmod 2
=(2{,}551{,}188{,}222+2{,}551{,}188{,}952)\bmod 2=0.
\]

* All 44 Core layers (3,168 jobs, 4,180,232,281 products) and 66 nonempty fringe layers through label 904 agree with `plan.log` at every cumulative job and product checkpoint. The status layer, job and product fields cover the fringe. Products are candidate combinations.
* The direct pass scanned 4,257,016 provisional singles, queried 1,921,732 direct entries and retained 549,896 roots. The remaining 632,959 exported keys occur at depths 1–4.
* Direct entries plus preserving edges reconcile exactly. `1921732 + 23659569 = 25581301 = 18359687 + 776007 + 6445607` (queries, filtered, suppressed duplicates). The 6,445,607 repeated candidates are internal. There are zero duplicate exported keys.
* Queries split as `18359687 = 17176832 + 1182855 + 0` (paired, expanded, open). The solver records 8,670 retries, 4 shortcut hits and 1,299,184,695 visits. The log contains 59 serial deep attempts. Visits count search work across attempts.
* Core legal castles sum to 821,362,143. Subtracting both easy counts leaves 25,634,268 cases, matching the logged Core queue. The two final reconciliations are `410678767 + 1718 = 410680485` and `410679938 + 1720 = 410681658`. The 3,438 residuals belong to the exit ledger. They do not enter census `open` or `hard`.

### Effective EP and raw FEN

\(V_{leg}\) retains a skipped square only if a **legal** en passant capture exists. Raw FEN records it after every double push. Both conventions here omit clocks. In `solve.cpp`, `double_W` and `double_B` count available double-push edges from non-checked Core sources by **resulting** actual turn. K has 6367295308 and 5830605265. k has 5830627032 and 6367269996. These are source-edge diagnostics, including possible departures from Core.

Both summary rows repeat the global exterior counters `active_ep_both = 0` and `twin_flags_both = 0`. The solver checks the legal-EP field and tests possible active alternatives to an empty effective field. A second scan found no opposing adjacent pawn pair on the required EP rank in any retained exterior record. A raw field can still be nonempty with no legal EP capture. Raw counting needs distinct last-double and empty-field histories by starter, including exterior successors and any differences hidden by effective-EP merging. Adding double-push counts to effective totals would assume those distinctions away. Accordingly `raw_total` is `null`, with no raw parity inferred.

## Gate 3 · Independent verification — PASS

**Provenance.** Pod A ran `OMP_NUM_THREADS=6 ./run_pod.sh full`. The solver logged 1819.68 s and peak 11788120 KiB. The 18 files in `c03_pod.tar.gz` match the workspace v1 sources byte for byte. v2/ (`v2/RESULTS.md`, archived by SHA-256) was a separate six-position promotion and capture diagnostic with an optional positive shortcut. It supplied no production counts or witnesses.

All seven entries of `out/SHA256SUMS` passed locally. It covers the binary, both castle TSVs, Core, status, summary and JSON. Its own SHA-256 is `960bbeccb21733bd6bcb41ed68f6525ae64232761c0e82f8ce6a755f544c4be7`. The other logs and witness files were checked separately. The JSON at the end of `verify.log` equals `result.json`. Core also matches the earlier local Core and S02 tables byte for byte, and the normalized residual set matches the earlier local Core run independent of ordering.

**Full replay.** The requested Python 3.13.12 interpreter lacked `chess` on its default path. I supplied the local workspace's pure Python package via `PYTHONPATH` and ran `verify.py full` on a copy because it replaces `result.json`. Local `chess` 2.0.0 passed. Both the entire verifier transcript and regenerated JSON differ from Pod A only in the version string (2.1.0 on Pod A). Production files were preserved.

* `games.tsv` has 70 rows and 70 distinct (starter, endpoint) pairs, including the 32 stripping prefixes. All games replayed from their declared starts.
* `walks.tsv` has 1,299 replayed paths, comprising 375 bridge, 315 excursion, 334 triangle and 275 king paths. `certificates.tsv` has 18 examples, six each for wait, knight and retro. Both routes to every sample child were replayed, with reflected moves checked. The eight synthetic control records and four control castle rows test both directions, active EP and mate. They are excluded from the census.
* `mates.tsv` and `open.tsv` each have zero bytes and zero rows. The verifier checked 80,342 exterior mirrors, covering all castles and the periodic sample without double counting. All 3,438 normalized residual parents allow O-O in both orientations.

**Second implementation.** [audit_c3.py](../../tracks/closure/c03_k_pair_exact/audit_c3.py) decodes squares individually and enumerates legal moves with python-chess for every record. It counted 23,659,569 preserving edges independently by excluding moves from e1 or h1 and captures on h1 in normalized K. It checked board validity, EP, checks for mate, castling eligibility, depth and turn. The unique key uses the three type words, turn-coded occupancy and EP byte, with K implicit. It excludes starter, depth, castle and mate metadata. All 1,182,855 keys are distinct.

| BFS depth | K | k | Combined |
|---:|---:|---:|---:|
| 0 | 274997 | 274899 | 549896 |
| 1 | 254822 | 254790 | 509612 |
| 2 | 45534 | 45530 | 91064 |
| 3 | 15258 | 15249 | 30507 |
| 4 | 888 | 888 | 1776 |
| **Total** | **591499** | **591356** | **1182855** |

Every flagged row matched the next exterior TSV index, actual mask, legal UCI, parent and replayed child, with no surplus or missing lines. The two exit files together contain 83,242 distinct actual parents and 83,242 distinct actual children. The independent Core join and both starter games are described below.

**Verification boundary.** This audit checks the complete exported ledger and its legal move count. It relies on the production frame coverage, Core classification and negative reverse searches. It does not rerun the full C++ search or reconstruct per-query cache events. Internal counts such as visits, retries, detours, filtered edges and suppressed duplicates are checked against the emitted records, available progress checkpoints and accounting identities to the extent logged. They cannot all be independently recovered from final keys. The emitted walk and castle samples do not constitute a proof file for every internal decision.

## Gate 4 · Established results and handoffs — PASS for C3

### C4 · Outgoing O-O to cr = 0

| Actual mask | UCI | Core legal | Core paired in v1 | Core residual | Exterior legal | All legal |
|---|---|---:|---:|---:|---:|---:|
| K | e1g1 | 410680485 | 410678767 | 1718 | 39902 | 410720387 |
| k | e8g8 | 410681658 | 410679938 | 1720 | 39902 | 410721560 |
| Total | | 821362143 | 821358705 | 3438 | 79804 | 821441947 |

All FEN fields below contain the first four components with effective EP. Both production TSVs are headerless and tab-delimited.

1. `/Users/computer/checkmate-work/tracks/closure/c03_k_pair_exact/out/castle_open.tsv` — 3,438 rows. Fields in order are normalized starter `s`, literal `core`, normalized K parent FEN. The normalized move is `e1g1`. For `s=1`, mirror to get k and `e8g8`. Join by (s, parent), since row order can vary.
2. `/Users/computer/checkmate-work/tracks/closure/c03_k_pair_exact/out/exterior_castles.tsv` — 79,804 rows. Fields are zero-based binary record index, actual cr (1 or 4), actual UCI, actual parent FEN and actual child FEN. These rows are already in actual colors. The child has no rights and empty EP. No second reflection is needed.
3. `/Users/computer/checkmate-work/tracks/closure/c03_k_pair_exact/out/exterior.bin` — 47,314,200 bytes, 1,182,855 headerless 40-byte records in BFS order. Read `<5Q` at byte offset `40 * index`. C4's binary reader numbers rows from 1, so its row is `index + 1`. This is the full exterior, including all flagged exits.

| Binary word | Definition |
|---|---|
| 1–3 | Little-endian unsigned 64-bit low-to-high type planes on a1 = 0 through h8 = 63. Codes 0 empty, 1 pawn, 2 knight, 3 bishop, 4 rook, 5 queen, 6 king. |
| 4 | Normalized White occupancy with e1 toggled for Black to move. A set e1 bit means White to move. Restore e1 by OR with 16. Black occupancy is occupied squares minus White. |
| 5 | Bits 0–7 encode EP square plus one, zero for none. Bit 8 is s, bit 9 legal O-O, bit 10 mate, bits 11–63 depth. All diagrams have K rights. Mirror only s = 1 to recover the actual position. |

[C4's Core evidence](c04_k_pair_castle_exits.md) predates the populated C3 exterior. The independent audit joined all 3,438 residuals one-to-one to `/Users/computer/checkmate-work/tracks/closure/c04_k_pair_castle_exits/certificates.jsonl` by normalized starter and parent. It matched each target after O-O and replayed the White-start and Black-start games for every target. Thus the existing C4 certificates cover this exact Core residual set. Keep the production residual counters unchanged. **C4 still needs to establish both-starter reachability for the 79,804 exterior children** or report and close exceptions. A legal child alone does not prove pairing. These exits affect downstream zero-right closure and cannot change the one-right census by returning to it.

### C5 and C6 · Incoming castling and full-standard counts

For each target, retain the exercised opposing right in addition to the surviving right up to the castle. The four possible projections are listed below. Rights names are unordered, so kK = Kk and kQ = Qk.

| Owner | Two-right source | Castle | Target | C3 exterior keys requiring this direction to be checked for overlap |
|---|---|---|---|---:|
| [C5](c05_kk_qq_castle_exits.md) | Kk (5) | e8g8 | K (1) | 587 |
| [C5](c05_kk_qq_castle_exits.md) | kK (5) | e1g1 | k (4) | 563 |
| [C6](c06_kq_qk_castle_exits.md) | Kq (9) | e8c8 | K (1) | 884 |
| [C6](c06_kq_qk_castle_exits.md) | Qk (6) | e1c1 | k (4) | 916 |

**Two separate tests are necessary.** Let \(I_{s,m}\) contain incoming landings and all their mask-preserving descendants for starter \(s\). Then
\[
U_m=(R^0_{W,m}\cup I_{W,m})\setminus(R^0_{B,m}\cup I_{B,m}).
\]
A paired two-right parent pairs its legal child. For single-starter parents the C5/C6 reports describe paired landings. Include both orientations, all paired parents and every common suffix when applying those results. This rules out new singles if every incoming key is paired in the unrestricted graph. A paired incoming path can still supply the **missing starter** to a fixed-mask single. Equality further requires excluding that overlap or proving pairing via fixed-mask histories themselves. In particular, if the common incoming set is \(I_m\), then \(U_m=U_m^0\setminus I_m\). Only after the intersection is proved empty can the counts transfer unchanged. Otherwise reconcile the affected keys and recompute the totals and parity.

**Overlap filter for C5/C6 and C15.** In normalized Core the Black c8 and f8 bishops survive behind their unmoved b7/d7 and e7/g7 pawns. The bishops could never have cleared the paths. [audit_geometry.py](../../tracks/closure/c03_k_pair_exact/audit_geometry.py) checks the same sufficient obstruction in the binary. All eight normalized Black pawns survive in each exterior key, excluding promotion replacements. Home-rank pawns cannot have moved and returned. Both barriers hold on 1,179,905 keys. Only the f8 barrier holds on 1,800 and only the c8 barrier on 1,150. Reflection translates this argument to White castling for k.

The resulting `incoming_review.tsv` is a supplemental index at `/Users/computer/checkmate-work/tracks/closure/c03_k_pair_exact/incoming_review.tsv`. It has a header and 2,950 rows with zero-based binary `index`, actual target `cr`, projected `incoming_cr` and possible prior `castle_uci`. The move describes an earlier history, not a move to play on the indexed key. These are candidates left by the obstruction test, **not** established overlaps, additional states or open fixed-mask queries. The file is separate from Pod A's manifest. Its SHA-256 is `8bef618e9ae139729217159a07ce19b06ebd5a9755cf0d457643abb2f3b47616`.

### C15 · Audit inputs and release condition

Use `/Users/computer/checkmate-work/tracks/closure/c03_k_pair_exact/` as the base. Pin `out/SHA256SUMS`, `out/solve.log`, `out/verify.log` and the three C4 files above. The three headered summary TSVs and JSON have the exact schemas in Gate 2. The remaining headerless TSVs use the following ordered fields.

| File under `out/` | Fields | Rows |
|---|---|---:|
| `games.tsv` | starter, endpoint FEN, space-separated UCI from that start | 70 |
| `walks.tsv` | label, source FEN, UCI sequence, destination FEN | 1299 |
| `certificates.tsv` | s, kind, normalized parent, castled child, other-starter base, UCI sequence from base | 18 |
| `mates.tsv` | actual cr, depth (−1 for Core), actual FEN | 0 |
| `open.tsv` | s, depth or literal `twin`, normalized FEN | 0 |

Run the following from the C3 directory. The temporary copy keeps the producer JSON intact. The second audit also reads C4's Core certificates. The geometry check regenerates the supplemental index.

```sh
set -eu
(cd out && LC_ALL=C shasum -a 256 -c SHA256SUMS)
base="$PWD"
py="$base/../../../../.venv/bin/python"
export PYTHONPATH="$base/../../../.venv/lib/python3.12/site-packages"
scratch=$(mktemp -d)
cp -R out "$scratch/"
(cd "$scratch" && "$py" -B "$base/verify.py" full > local.log)
"$py" -B audit_c3.py
"$py" -B audit_geometry.py
```

**Release condition.** Carry the effective fixed-mask pair parity 0, the scoped zero-mate finding and the outgoing edge counts into the C15 ledger. Reconcile the incoming histories and surviving singletons before recording full-standard one-right totals. Verify C4's exterior pairing separately before releasing the downstream castling conclusion. Neither full-standard parity nor a raw-FEN total is certified by this report.
