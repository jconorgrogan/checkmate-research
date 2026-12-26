from pathlib import Path
from verify_ledger import summary
D=Path.cwd()
O=D/'out'
R=D.parents[2]/'reports/closure/c01_kq_qk_exact.md'
assert D.name=='c01_kq_qk_exact'
def block(name):
    return '\n```text\n'+(O/name).read_text()+'```\n'
t=summary('summary.tsv')
assert t[9,'core'][2]==1476759396 and t[6,'core'][2]==1476759352
assert all((O/f).read_text().strip().endswith('failures=0') for f in ('verify.log','verify_branches.log','integrity.log','closure.log'))
s='''# C1 · Exact Buchanan Tier-1 closure for Kq and Qk

**Closed with zero unresolved keys and zero checkmates.** The effective-EP union contains **2,954,156,374** White-start-only keys. The raw-FEN union contains **16,744,202,326**. Both unions have parity **0**. The two raw counts are individually odd.

The domain is orthodox chess from the initial array with either starter, without clocks, repetition or draw stopping. U is the set reachable with White starting and unreachable with Black starting. WTM and BTM denote the literal endpoint turn. V_leg retains a target only if there is a legal EP capture. Raw FEN retains the skipped square after every double push. Both use placement, turn and exact rights.

## Final counts

| Convention | Rights | WTM | BTM | Total | mod 2 | Mates | Open |
|---|---|---:|---:|---:|---:|---:|---:|
'''
for g,name in [('core','A7 core'),('LEGAL','V_leg'),('RAW','Raw FEN')]:
    for c,label in [(9,'Kq (9)'),(6,'Qk (6)'),(0,'Union')]:
        w,b,z=t[c,g] if c else [sum(t[x,g][i] for x in [9,6]) for i in range(3)]
        s+=f'| {name} | {label} | {w:,} | {b:,} | {z:,} | {z%2} | 0 | 0 |\n'
s+='''
The V_leg increments over the original checkpoint are 68 per mask. Kq gained 16 WTM and 52 BTM. Qk gained 52 WTM and 16 BTM. The final difference is 178. The masks are disjoint. Reversing ranks, exchanging colours and flipping turn pairs the two-starter intersection across masks without fixed points. Thus the parity of the ordinary White-start reachable union is also 0 under each convention.

### Verbatim final summary.tsv
'''+block('summary.tsv')+'''
## Closure evidence

I copied S03 into C1 and kept the inherited output in `inherited_s03/`. There was no mixed.bin in the workspace at initial inspection. The local build used Apple Clang, C++20, Homebrew libomp, four workers, assertions enabled and the read-only `../../t20_cleanroom_qc` header. All processing was local. An initial unmodified-search pass was stopped after a confirmed 3,000,000-node cutoff. Its completed first 585,942 rows match the new run byte for byte.

The clean pass used `S03_LIMIT=3000000` and the a3 refinement below. It covered 13,728 core frames, 2,050,307,032 core products, 605,840 envelope frames and 87,703,129,984 envelope products. The fixed-mask forward search expanded through depth eight, with the last new keys at depth seven. The raw pre-merge log in `clean/out/solve.log` and its copy in `out/solve.log` end with 32 open **depth-three** rows. The final authority is `out/closure.log`, `out/summary.tsv` and the empty `out/open.tsv`. The pre-merge 638,874 records plus 32 individually closed rows give 638,906. The pre-merge 12,167,901 forward edges plus 640 edges from those rows give the independently recounted 12,168,541.

### Original and subsequent frontier

* The 32 original depth-two bishop captures were single-starter. `roots.cpp` rebuilt the core without the envelope and ran a fresh reverse queue for each row. Eight queues each exhausted at 53, 59, 60 and 66 nodes. The depth-six position had both starters. Its second arrival was found after 927,921 dequeues. The original arrival is independently recovered from a depth-five parent in `depth6-arrivals.tsv`. The other arrival includes `g2g1n` and is printed below. Its base has a3, Rb1 and Rg8 displaced. Both searches and the replay use the actual turn.
* The 32 roots had 576 fixed-mask moves. Of these 472 were paired and 104 were single-starter children. The 104 arose from 16 a2a3, 16 a2b3, 16 c2b3, 16 c2c3, 8 e2e3 and 32 f2f3. The clean pass already contained 72 of these. The remaining 32 captures on b3 are stored in `solved-depth3.tsv`, 16 per starter. Fresh searches in `certify.cpp` exhausted all 104 exclusions in 55–203 visits each. Their 2,368 fixed-mask moves were all paired. This ends the supplemental subtree. The other 888 moves from the 136 sources lose rights.
* For 2,704 paired children a suffix starts at a certified paired first exit. The base is outside the core, has an actual legal edge from a reachable core parent and is absent from the completed 365,366-row depth-zero single-starter set. This use of absence requires the complete first-exit pass. No arbitrary off-table position is labelled paired. For the other 136 children, `routes.py` constructs two complementary core starts. A split g-pawn advance changes the starter. The pawn captures on h7, the h8 rook recaptures and the remaining moves restore the requested endpoint. Both routes were replayed for every target. The stored candidate suffixes in `trial/last138.tsv` are checked again by `certify.cpp`. The program verifies base membership, replays moves, and reruns single-starter exclusions. Python independently regenerates every outgoing move and checks exact child sets and both orientations.
* The strengthened material cut in `retro.hpp::wallKq` allows a2 or a3 with b2 through g2 intact. A pawn on a3 must come from a2 since b2 never moved. With eight black pawns, both black rooks and bishops, at least 15 black men, g7 and h7 or h6, White has made at most one capture. The h-pawn cannot pass the h-pawn on its own file, get around g7 after changing files, or promote. A g-file survivor requires one black loss. Under the extra c1 bishop condition the white queen is boxed and both bishops can only have stayed home or died. Black b7, c7 and c6 require d7xc6. With both white rooks and knights surviving there is no c6 victim. The clean pass used the narrower two-black-knight case. The continuation also covers a missing knight with the queen present. The exclusion relies on the one-capture bound and permits either missing officer type.

## Raw-FEN accounting and mate check

For each mask and literal turn, **RAW = LEGAL + D − active + A+ − A−**. A nonempty raw target determines its last double and source placement. Previous EP fields cannot affect a double, so the source is counted once per exclusive EP-erased fibre. `sweep.hpp` counts clear doubles from unchecked dense sources. `export.cpp` recounts the dense contribution, tests ambiguous EP fibres, and generates legal doubles from the V5 and sparse sources. There were 3,160,392 such nondense doubles, with no mating result.

A paired effective position can have an exclusive raw dash only when the other starter needs a double. The saturation pass logs any necessary double entry lacking paired non-double arrivals. The retrograde pass adds paired candidates with a geometrically possible double. The continuation includes all 600 distinct effective-empty children of the 32 added rows conservatively. `raw.cpp` tested 298,508 + 459,262 + 600 = 758,370 distinct candidates under NONE_RAW, which forbids a last double. It made 11,264,221 visits with zero open and 304,316 exclusive raw dash keys. No empty effective single lost its dash. Every such sparse key has a replayed non-double parent and the dense core has no terminal double. The 640 active keys per mask are each counted exactly once.

In the dense core the only possible check is a knight. The two home pawns at c2 and g2 exclude those origins, leaving d3 or f3. Two knight checks cannot arise on one legal last move. The home e-pawn can take the sole checker without exposing a slider. Reflect for Black. A dense-source double cannot check the fixed enemy king, and it cannot uncover a home slider or wing rook against that king. V5 and the entire sparse ledger were tested for mate. Python also checked the raw additions. This establishes zero mates in both conventions.

## Handoff to C6

All output paths below are absolute. The per-mask exports include the overlapping historical EP family so C6 can scan every sparse key. The 319,520 Kq rows split 138,992 WTM and 180,528 BTM. The 319,386 Qk rows split 180,486 WTM and 138,900 BTM. The sparse scan found 37,582 e1g1 and 52 e8c8 in Kq, and 37,573 e8g8 and 52 e1c1 in Qk. V5 adds 320 short castles per mask separately. Dense short castles require the core traversal.
'''
for x in ['mixed.bin','Kq.bin','Kq.tsv','Qk.bin','Qk.tsv','castle_sources.tsv','SCHEMA.md','SHA256SUMS']:
    s+=f'\n- `{O/x}`'
s+='\n\n'+(O/'SCHEMA.md').read_text().replace('# C1 handoff to C6','### Ledger formats').replace('## Binary','### Binary').replace('## Census boundary','### Census boundary')
s+='''
## Gate 1–4 self-audit

| Gate | Verdict | Test and proof boundary |
|---|---|---|
| 1 · Premises | PASS | Both-starter eight-ply rook strippers were replayed for each mask. They restore placement, turn and empty EP. Rights decrease, so kings and protected rooks never moved and no castle occurred in a history retaining both rights. Erasing unused rights preserves such a transcript. Prefixing the stripper proves the converse. No higher-clan parity or castling-destination assumption enters C1. |
| 2 · Prose and code | PASS | Core means v4 + patch + v5 + historical_s0. LEGAL means v4 + patch + v5 + the deduplicated sparse ledger. The verifier compares all 30 A7 W/B/T cells by cr, checks tau and expanded, and compares both input files bytewise. The raw identity is checked by turn. The two literal ledgers reconstruct the normalized one exactly. |
| 3 · Adversarial cases | PASS | Reflection swaps turn, starter, colour and EP rank. Both rook strippers, both castle lengths, attacked transit squares, lost rights, pinned and legal EP, underpromotion and the complete supplemental move sets were checked. A node ceiling produces an open row. Only a witnessed second starter or exhaustion with valid cuts closes a query. |
| 4 · Forced and assumed | PASS for C1 | Starter bits are inherited only from reachable parents or replayed paths. A single starter requires exclusion of the other. The proof uses the S03 dense-core confinement and phase argument, A7 corrected meeting classification, and the clean-room engine. The A7 games and gate predicates were rechecked. Python does not independently enumerate the billions of core products or re-prove every reverse cut. No status of a one-right castling destination is posited. |

The counts are computational results under those premises. The raw totals were computed by the C++ source-fibre and restricted-last-ply passes. Python verified the ledger, additions, arithmetic and local move semantics. It did not enumerate a second full raw graph.

## Reproduction and verification

Working directory is `'''+str(D)+'''`. Run `bash run_c1.sh` to reproduce the clean pass and the continuation with the saved trial witnesses. `bash run_c1.sh resume` uses the already certified branch files and clean output. The solve stage deliberately retains its pre-merge cutoffs for audit. The source S03 directory was left unchanged.

The local package is python-chess 2.0.0. The copied `verify.py` accepts this version with assertions enabled. Its C1 mode retains the core, meeting games, walks, binary scans and arithmetic, and compares every sparse castle with the exported move and child. The original four-clan destination-join section is separate. Those proofs belong to C6 and the other castling tracks. Earlier exploratory logs are under `trial/`. Two missing text suffixes caught by replay were corrected before the final checks.

### Verbatim python-chess outputs
'''
for x in ['verify.log','verify_branches.log','integrity.log','closure.log']:s+='\n#### '+x+'\n'+block(x)
s+='\n### File integrity\n'+block('SHA256SUMS')+block('checksum.log')
R.write_text(s)
print(R,R.stat().st_size)
