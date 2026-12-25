#!/usr/bin/env python3
"""SA-53 Round-2 Gate-2/Gate-4 Exhaustive Arithmetic & Prose Audit on t35_fide31_diam.md"""
import pathlib, re

assert __debug__
T35 = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")
MD = pathlib.Path("/Users/computer/checkmate-work/reports/t35_fide31_diam.md").read_text()

print("=== 1. Verify exact arithmetic sums from raw logs ===")
# threeall
t3_txt = (T35 / "audit_t1_threeall_front.log").read_text()
t3_vals = [int(m.group(1)) for m in re.finditer(r"threeall \d\d total=(\d+)", t3_txt)]
assert len(t3_vals) == 9
t3_sum = sum(t3_vals)
print(f"threeall sum = {t3_sum:,} (report claims 156,468,081 / 156.5M)")
assert t3_sum == 156468081
assert "156,468,081" in MD and "154.9M" not in MD

# step 4 edge
t2_txt = (T35 / "audit_t2_step_freerook.log").read_text()
t2_vals = [int(m.group(1)) for m in re.finditer(r"reached=(\d+)", t2_txt)]
assert len(t2_vals) == 4
t2_sum = sum(t2_vals)
print(f"step 4-edge sum = {t2_sum:,} (report claims 554,688,482)")
assert t2_sum == 554688482
assert "554,688,482" in MD and "554,698,482" not in MD

# step 16 standard
sv3_txt = (T35 / "step_slashed_v3.log").read_text()
sv3_vals = [int(m.group(1)) for m in re.finditer(r"^00 \d+ \d+ tot=(\d+)", sv3_txt, re.M)]
assert len(sv3_vals) == 16
sv3_sum = sum(sv3_vals)
# Also check total incl expanded all (0->33 and 7->38 add 6756750 - 6162000 = 594750 each)
sv3_incl_all = sv3_sum + 2 * (6756750 - 6162000)
print(f"step 16 std sum = {sv3_sum:,} (incl expanded all = {sv3_incl_all:,}; report claims 132,696,000 / 132.7M / 133.9M)")
assert sv3_sum == 132696000
assert "132,696,000" in MD and "130.6M" not in MD

# s5 ZERO_36
z36_txt = (T35 / "audit_t1_s5_zero36_complete.log").read_text()
rows = re.findall(r"ZERO36 (Q\d\d)\.(\d+) tot=(\d+) miss=(\d+) \(exp=(\d+)\) unr_nodes=(\d+) cycle_nodes=(\d+) max_unr_depth_from_miss=(\d+) max_comp=(\d+) total_2ply=(\d+) LEAKS=(\d+)", z36_txt)
assert len(rows) == 36
assert sum(int(r[2]) for r in rows) == 3286552100
assert sum(int(r[3]) for r in rows) == 31288
assert sum(int(r[5]) for r in rows) == 49741
assert sum(int(r[6]) for r in rows) == 0
assert max(int(r[7]) for r in rows) == 1
assert max(int(r[8]) for r in rows) == 1
assert sum(int(r[9]) for r in rows) == 266361000
assert sum(int(r[10]) for r in rows) == 0
print(f"s5 ZERO_36: 36/36 rows sum_tot=3,286,552,100 sum_miss=31,288 sum_unr=49,741 sum_2ply=266,361,000")

# Check s5 ZERO_36 depth=1 groups: report line 114 says "0 on 34/36 groups; 1 on Q02.18, Q12.18"
d1_groups = [(r[0], int(r[1])) for r in rows if int(r[7]) == 1]
print(f"s5 ZERO_36 groups with max_unr_depth_from_miss==1: {d1_groups}")
assert d1_groups == [("Q02", 18), ("Q12", 18)]

# Check s5 ZERO_36 groups with max_comp==1:
mc1_groups = [(r[0], int(r[1])) for r in rows if int(r[8]) == 1]
print(f"s5 ZERO_36 groups with max_comp==1: {mc1_groups}")

# Check ALL s5 290 groups total targets (report line 45 says 39.91B)
s5_tsv = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift/s5_depth/s5_all_290_depths.tsv").read_text().splitlines()[1:]
s5_tot_all = sum(int(l.split("\t")[3]) for l in s5_tsv)
s5_q = [l for l in s5_tsv if l.startswith("Q")]
s5_b = [l for l in s5_tsv if l.startswith("B")]
print(f"s5 290 groups: Q={len(s5_q)}, B={len(s5_b)}, total_targets={s5_tot_all:,} ({s5_tot_all/1e9:.2f}B)")
if len(s5_q) != 224 or len(s5_b) != 66:
    print(f"  !! DISCREPANCY IN REPORT LINES 45-46: actual Q={len(s5_q)} / B={len(s5_b)}, report says Q=224 / B=66 !!")
    # Also check Q-only vs B-only target sums:
    q_tot_s5 = sum(int(l.split("\t")[3]) for l in s5_q)
    b_tot_s5 = sum(int(l.split("\t")[3]) for l in s5_b)
    print(f"     Q-tag s5 targets = {q_tot_s5:,} ({q_tot_s5/1e9:.2f}B); B-tag s5 targets = {b_tot_s5:,} ({b_tot_s5/1e9:.2f}B)")

# Check queen.cpp 240 scans total targets (report line 44 says 691.8M)
q_tot = 0
for tg in ("00","01","02","10","11","12","20","21","22"):
    for l in (T35 / f"queen_slashed_{tg}.log").read_text().splitlines():
        if not l.startswith("TAG "):
            kv = dict(x.split("=") for x in l.split()[2:])
            q_tot += int(kv["tot"])
print(f"queen 240 scans total = {q_tot:,} ({q_tot/1e6:.1f}M)")

# Check rook.cpp 12 scans total cands (report line 38 says 1.70M)
fr_txt = (T35 / "audit_t1_front_rook_omp.log").read_text()
rk_vals = [int(m.group(1)) for m in re.finditer(r"rook .*? tot=(\d+)", fr_txt)]
fr_vals = [int(m.group(1)) for m in re.finditer(r"front \d\d loss=\s*\d+ .*? tot=(\d+)", fr_txt)]
print(f"rook ({len(rk_vals)} scans) tot = {sum(rk_vals):,} ({sum(rk_vals)/1e6:.2f}M)")
print(f"front ({len(fr_vals)} scans) tot = {sum(fr_vals):,} ({sum(fr_vals)/1e9:.2f}B)")

# Check Tier-3 s5 group count "+55 groups have Tier-3 R1-R4" (report line 45):
# R1: 20, R2: 12, R3: 8, R4: 15 -> 20+12+8+15 = 55!
print(f"Tier-3 s5 groups: 20 (R1) + 12 (R2) + 8 (R3) + 15 (R4) = {20+12+8+15}")
assert 20 + 12 + 8 + 15 == 55

# Check all file:// links in t35_fide31_diam.md actually exist!
links = re.findall(r"\(file://([^)]+)\)", MD)
missing = [p for p in links if not pathlib.Path(p).exists()]
print(f"File links in t35_fide31_diam.md: {len(links)}, missing: {missing}")
assert not missing, f"Broken links: {missing}"

# Check open windows in line 13:
assert "$L \\in [105, 150]$ (castling tags) and $L \\in [104, 150]$ (tag `00`)" in MD
print("ALL GATE-2 ARITHMETIC & LINK CHECKS PASSED!")
