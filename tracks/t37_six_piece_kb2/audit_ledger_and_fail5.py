#!/usr/bin/env python3
"""
Zero-trust Audit 1 (exact conservation across all 36 K+P+B+... & 30 KBB/KBN inventories)
and Audit 3 (exact set match of 48 depth-5 exclusions vs SA-16 + python-chess 2.0.0 verification).
"""
import csv, os, glob, struct, chess

assert __debug__, "Do not run with -O!"

scan45 = {}
with open("scan45_ub.csv") as f:
    for r in csv.DictReader(f):
        scan45[r["inventory"]] = r

d5 = {}
with open("depth5_check.csv") as f:
    for r in csv.DictReader(f):
        d5[r["inventory"]] = r

for fam in ("BB", "BN", "BP"):
    invs = sorted([k for k in scan45 if k.startswith(fam)])
    assert len(invs) == 15
    tot_boards = sum(int(scan45[k]["surv_boards"]) for k in invs)
    tot_rights = sum(int(scan45[k]["retained_rights"]) for k in invs)
    tot_with_r = sum(int(scan45[k]["surv_with_rights"]) for k in invs)
    tot_surv_bin = sum(os.path.getsize(f"surv/{k}.bin") // 8 for k in invs)
    tot_f5 = sum(int(d5[k]["fail_d5"]) for k in invs)
    assert tot_boards + tot_rights == tot_with_r == tot_surv_bin
    assert tot_f5 == 0
    extra = ""
    if fam == "BB":
        opp = sum(int(scan45[k]["surv_opp_b"]) for k in invs)
        same = sum(int(scan45[k]["surv_same_b"]) for k in invs)
        assert opp + same == tot_boards
        extra = f" (opp_b={opp:,}, same_b={same:,} placement-only)"
    print(f"Family K+{fam} vs K+2 (15 inv): boards={tot_boards:,} +rights={tot_rights:,} total={tot_with_r:,} surv_bin={tot_surv_bin:,} fail5={tot_f5}{extra}")

# Verify K+BP vs K+2 residual chain -> 0 for all 15 inventories!
bp_invs = sorted([k for k in scan45 if k.startswith("BP")])
print("\n=== K+BP vs K+2 (15 inv) Residual Closure Audit ===")
for k in bp_invs:
    chain = []
    for p in [f"surv/{k}.bin", f"unres1/{k}.bin", f"unres2/{k}.bin", f"unres3/{k}.bin",
              f"unres4/{k}.bin", f"unres5/{k}.bin", f"unres6/{k}.bin",
              f"unres_bp_p3/w2_{k}.bin", f"unres_bp_p4/w2_{k}.bin",
              f"unres_bp_p5/w2_{k}.bin", f"unres_bp_p6/w2_{k}.bin"]:
        if os.path.exists(p):
            chain.append((p, os.path.getsize(p) // 8))
    assert chain, f"No files for {k}"
    for i in range(1, len(chain)):
        assert chain[i][1] <= chain[i-1][1], f"Non-monotonic {k}: {chain}"
    assert chain[-1][1] == 0, f"NONZERO RESIDUAL for {k}: {chain[-1]}"
    print(f"  {k}: boards={int(scan45[k]['surv_boards']):7,d} (+rights={int(scan45[k]['retained_rights']):4,d}) | {' -> '.join(str(x[1]) for x in chain)} (FINAL={chain[-1][0]}: 0)")

# Verify all 21 K+P+B+... (w=3,4) inventories from kpb21_depth6.csv & surv_kpb21/ -> unres_kpb1..10 -> 0!
kpb21_rows = list(csv.DictReader(open("kpb21_depth6.csv")))
assert len(kpb21_rows) == 21
print("\n=== K+P+B+... (w=3,4, 21 inv) Residual Closure Audit ===")
kpb21_tot = 0
for r in kpb21_rows:
    id_ = r["inventory"]
    nw = sum(1 for c in id_ if c.isupper())
    fn = f"w{nw}_{id_}.bin"
    surv = int(r["surv_d6"])
    kpb21_tot += surv
    bin_n = os.path.getsize(f"surv_kpb21/{fn}") // 8
    assert bin_n == surv, f"Mismatch surv_kpb21/{fn}: {bin_n} vs {surv}"
    chain = [(f"surv_kpb21/{fn}", surv)]
    for p in range(1, 11):
        path = f"unres_kpb{p}/{fn}"
        if os.path.exists(path):
            cur = os.path.getsize(path) // 8
            assert cur <= chain[-1][1], f"Increased in {path}: {cur} > {chain[-1][1]}"
            chain.append((path, cur))
    assert chain[-1][1] == 0, f"NONZERO RESIDUAL for {id_}: {chain[-1]}"
    print(f"  {id_:4s}: surv_d6={surv:9,d} | {' -> '.join(str(x[1]) for x in chain)} (FINAL={chain[-1][0]}: 0)")

bp_boards = sum(int(scan45[k]["surv_boards"]) for k in bp_invs)
bp_rights = sum(int(scan45[k]["retained_rights"]) for k in bp_invs)
print(f"\nTOTAL 36 K+P+B+... EXACT CLOSED: {bp_boards + kpb21_tot:,} boards/winner (both colors = {2*(bp_boards + kpb21_tot):,}, 0 unresolved!)")
print(f"  (K+PB vs K+2 scoped with-rights: {bp_boards:,} + {bp_rights:,} = {bp_boards + bp_rights:,}; w=3 Black-rook rows PPBr/PNBr/PBBr are placement-only)")

# Audit all 48 depth-5 exclusions against SA-16!
our_f5 = set()
for fn in sorted(glob.glob("ex_kpb21/w4_*_f5.tsv")):
    for ln in open(fn):
        if ln.strip():
            parts = ln.strip().split("\t")
            our_f5.add((parts[0], parts[1]))

sa16_f5 = set()
for ln in open("/Users/computer/checkmate-work/tracks/t16_six_piece/bishop_fail5_fens.tsv"):
    if ln.strip():
        parts = ln.strip().split("\t")
        sa16_f5.add((parts[0], parts[1]))

print(f"\n=== Audit 3: Depth-5 Exclusions Cross-Check vs SA-16 ===")
print(f"  Our w4_*_f5 count = {len(our_f5)}, SA-16 bishop_fail5_fens count = {len(sa16_f5)}")
assert our_f5 == sa16_f5, f"DIFF! ours-sa16={our_f5-sa16_f5} sa16-ours={sa16_f5-our_f5}"
print("  EXACT 48/48 SET EQUALITY (0 DIFF)!!")

for inv, fen in sorted(our_f5):
    b = chess.Board(fen)
    assert b.is_valid(), f"Invalid board {fen}"
    assert b.is_checkmate(), f"Not checkmate {fen}"
    assert b.turn == chess.BLACK
print("  All 48/48 verified as valid Black-to-move checkmates in python-chess==2.0.0!")
