#!/usr/bin/env python3
"""
SA-53 Gate-2 & Gate-4 Exact Arithmetic, Log, and Prose-to-Theorem Auditor!
Checks EVERY SINGLE NUMBER in /Users/computer/checkmate-work/reports/t35_fide31_diam.md!
"""
import ast, pathlib, re
from collections import Counter
import chess

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
P31_00 = P31 / "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof"
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
T35 = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")

print("=== 1. STEP 4 EDGE CAPTURES SUM (t35_fide31_diam.md claims 554,698,482) ===")
t2_txt = (T35 / "audit_t2_step_freerook.log").read_text()
nums = [int(m) for m in re.findall(r"reached=(\d+)", t2_txt)]
print(f"  Per-capture reached: {nums}")
print(f"  EXACT SUM = {sum(nums):,} (report claims 554,698,482 -> DIFF = {sum(nums) - 554698482:+,}!!)")

print("\n=== 2. THREEALL TOTAL STATES (report claims 154.9M) ===")
t1a = (T35 / "audit_t1_threeall_front.log").read_text()
ta_nums = [int(m) for m in re.findall(r"threeall \d\d total=(\d+)", t1a)]
print(f"  9 tags sum = {sum(ta_nums):,} ({sum(ta_nums)/1e6:.2f}M)")

print("\n=== 3. ROOK.CPP TOTAL STATES (report claims 1.70M cands) ===")
t1b = (T35 / "audit_t1_front_rook_omp.log").read_text()
rk_nums = [int(m) for m in re.findall(r"rook \d\d lost=\d reached=(\d+)", t1b)]
print(f"  12 scans reached sum = {sum(rk_nums):,} ({sum(rk_nums)/1e6:.2f}M)")

print("\n=== 4. FRONT.CPP 36 SCANS & 24 ZERO-EXTRA vs 12 OPEN-FILE ===")
fs_rows = [l for l in (T35 / "front_slashed_12.log").read_text().splitlines() if l.startswith("front_slashed ")]
print(f"  front_slashed_12 rows: {len(fs_rows)}, max_base={max(int(re.search(r'max_base=(\d+)', l).group(1)) for l in fs_rows)}, max_nz={max(int(re.search(r'max_nz=(\d+)', l).group(1)) for l in fs_rows)}")

print("\n=== 5. STEP.CPP 16 CAPTURES TOTAL TARGETS (report claims 130.6M+ vs P31_00 README 132,696,000) ===")
st_rows = [l for l in (T35 / "step_slashed_v3.log").read_text().splitlines() if l.startswith("00 ")]
st_tots = [int(re.search(r"tot=(\d+)", l).group(1)) for l in st_rows]
print(f"  16 captures std tot sum = {sum(st_tots):,} ({sum(st_tots)/1e6:.2f}M)")

print("\n=== 6. QUEEN_SLASHED 240 SCANS (report claims 691.8M targets, 145 fewer misses across 21 scans, max=14) ===")
orig_q = {}
for l in (T06 / "seed_depths/queen_depths.txt").read_text().splitlines():
    tg, d, reach, tot, miss, ma, mt = l.split()
    orig_q[(tg, int(d))] = (int(reach), int(tot), int(miss), int(ma), int(mt))
new_q = {}
for tg in ("00", "01", "02", "10", "11", "12", "20", "21", "22"):
    for l in (T35 / f"queen_slashed_{tg}.log").read_text().splitlines():
        if l.startswith("TAG "): continue
        p = l.split(); kv = dict(x.split("=") for x in p[2:])
        new_q[(tg, int(p[1]))] = (int(kv["reach"]), int(kv["tot"]), int(kv["miss"]), int(kv["max_all"]), int(kv["max_target"]))
q_tot = sum(v[1] for v in new_q.values())
q_red = sum(orig_q[k][2] - new_q[k][2] for k in orig_q)
q_red_scans = sum(1 for k in orig_q if new_q[k][2] < orig_q[k][2])
q_max_by_tag = {tg: max(v[4] for (t, _), v in new_q.items() if t == tg) for tg in ("00","01","02","10","11","12","20","21","22")}
q_max_all_by_tag = {tg: max(v[3] for (t, _), v in new_q.items() if t == tg) for tg in ("00","01","02","10","11","12","20","21","22")}
print(f"  queen tot={q_tot:,} ({q_tot/1e6:.2f}M), miss_red={q_red} across {q_red_scans} scans")
print(f"  max_target by tag: {q_max_by_tag}")
print(f"  max_all by tag:    {q_max_all_by_tag}")

print("\n=== 7. CHECK REPORT LINE 17: TAG 00 GLOBAL WORST CLOCK (claims <= 19, L <= 130) ===")
# Check EVERY tag-00 component!
# - step: 12 non-edge <= 16; 4 edge <= 25 (Tier-2 full-FIDE closed L<=150)
# - front: 00 loss=0 (<=36, Tier-1 closed), 00 loss=7 (<=37, Tier-1 closed), 00 loss=16,23 (<=18)
# - corner: <= 8 (max_t=4 + 4 cr.py)
# - late: pm0 <= 11 (7 + 4 lr.py), pmnz <= 17 (13 + 4 lr.py)
# - qlate: m0 <= 18 (14 + 4 qlr on d=32,39; <= 17 on 10 qr-reconciled dests), nz <= 19 (15 + 4 qlr/qlend on d=22)
# - threeall 00: <= 35 (Tier-1 closed)
# - rook 00: <= 37 (Tier-1 closed)
# WAIT A SECOND!! CHECK `qlate_reconcile_10.cpp` FOR `d = 17` and `d = 22`!!
# In `qlate_reconcile_10.log`:
#   d=17: max_m0_t=17, max_nz_t=13, miss=1157 (m0=0, nz=1157) -> 13+4=17
#   d=22: max_m0_t=17, max_nz_t=15, miss=1157 (m0=0, nz=1157) -> 15+4=19!
# WAIT A SECOND!! CHECK `qlate_reconcile_10.cpp` LINE 151:
#   {17, 1157, 13}, {22, 1157, 13}, {35, 432, 12}, {36, 432, 12},
#   {41, 11060, 12}, {42, 742, 12}, {43, 432, 12}, {44, 432, 12}, {45, 742, 12}, {46, 11202, 12}
# Verify q_ub in qlate_reconcile_10.cpp matches queen_slashed_00.log!
for d, q_ub in [(17,13),(22,13),(35,12),(36,12),(41,12),(42,12),(43,12),(44,12),(45,12),(46,12)]:
    r_, t_, mi_, ma_, mt_ = new_q[("00", d)]
    assert mt_ == q_ub, f"Mismatch d={d}: queen_slashed_00 mt={mt_} vs q_ub={q_ub}"
print("  All 10 qlate_reconcile_10 q_ub values match queen_slashed_00.log max_target exactly!")

# WAIT A SECOND!! CHECK `qlate_reconcile_10.cpp` LINE 180-186!!
# When `qlate_reconcile_10.cpp` seeded ALL o.fresh targets at `qr_clk = q_ub + 4 <= 17`,
# did ANY of those 10 dests have a `mask == 0` non-fresh mode (digit == 4 on edge-D wing!)??
# Check: none of {17, 22, 35, 36, 41, 42, 43, 44, 45, 46} are edge double-pushes ({24, 31, 32, 39})!
# So for all 10 dests, `o.mask == 0` <=> `o.fresh == true`!
# WAIT: what about `d = 32` (`a5`) and `d = 39` (`h5`)? In `queen_slashed_00.log`, how many misses do `d=32, 39` have?!
print(f"  queen_slashed_00 d=32: {new_q[('00', 32)]}")
print(f"  queen_slashed_00 d=39: {new_q[('00', 39)]}")
# BOTH d=32 and d=39 have miss=0 in queen_slashed_00!!

print("\n=== 8. CHECK w5c3 + w5ucorner EXACT BREAKDOWN (report lines 60-62) ===")
import sys
sys.path.insert(0, str(P31 / "s5"))
sys.path.insert(0, str(T35))
from inspect5 import parse as parse_s5
import repair_31_deep as r31

s5_nz_mt = {}; s5_nz_mp = {}
for l in (T06 / "s5_depth/s5_all_290_depths.tsv").read_text().splitlines()[1:]:
    grp, ds, fr, tg, lf, mp0, mt0, mpnz, mtnz = l.split("\t")
    s5_nz_mt[(grp, int(ds))] = int(mtnz)
    s5_nz_mp[(grp, int(ds))] = int(mpnz)

sa6_c3 = {tuple(ast.literal_eval(l)[:2]) for l in (T06 / "w5c3_zero_excess_repairs.txt").read_text().splitlines()}
c3_orig_z = c3_rem_rst = c3_rem_nz = 0
c3_rst_max = c3_nz_mt_max = c3_nz_mp_max = 0
c3_seed_not_target = 0
for l in (P31 / "w5c3/joins.cert").read_text().splitlines():
    if not l.strip(): continue
    p, a, old_seed, old_r = ast.literal_eval(l)
    if (p, a) in sa6_c3: continue
    pb = parse_s5(p); pb.halfmove_clock = 0
    for u in a: pb.push_uci(u)
    oc = pb.halfmove_clock
    sb = parse_s5(old_seed); sb.halfmove_clock = 0; hr = False
    for u in old_r.split():
        mv = chess.Move.from_uci(u)
        if sb.is_capture(mv) or sb.piece_type_at(mv.from_square) == chess.PAWN: hr = True
        sb.push(mv)
    if hr and sb.halfmove_clock <= oc: c3_orig_z += 1
    elif hr:
        c3_rem_rst += 1; c3_rst_max = max(c3_rst_max, sb.halfmove_clock)
    else:
        assert r31.is_mask_nonzero(old_seed)
        # Verify old_seed is a strict s5 TARGET!
        sp = old_seed.split()
        if r31.strict_s5_paired(parse_s5(old_seed), sp[0]) != old_seed: c3_seed_not_target += 1
        c3_rem_nz += 1
        c3_nz_mt_max = max(c3_nz_mt_max, s5_nz_mt[(sp[0], int(sp[1]))] + len(old_r.split()))
        c3_nz_mp_max = max(c3_nz_mp_max, s5_nz_mp[(sp[0], int(sp[1]))] + len(old_r.split()))
print(f"  w5c3: orig_z={c3_orig_z}, sa6={len(sa6_c3)}, tot_z={c3_orig_z+len(sa6_c3)}/7314, rem_rst={c3_rem_rst} (max={c3_rst_max}), rem_nz={c3_rem_nz} (mt_max={c3_nz_mt_max}, mp_max={c3_nz_mp_max}, seed_not_target={c3_seed_not_target})")

sa6_u = {tuple(ast.literal_eval(l)[:4]) for l in (T06 / "w5ucorner_zero_excess_repairs.txt").read_text().splitlines()}
sa35_u = {ast.literal_eval(l)[0] for l in (T35 / "w5ucorner_sa35_new_repairs.txt").read_text().splitlines()}
u_orig_z = u_rem_rst = u_rem_nz = 0
u_rst_max = u_nz_mt_max = u_nz_mp_max = 0
u_seed_not_target = 0
wdir = P31 / "w5ucorner"
for g in sorted(x.name[:-11] for x in wdir.glob("*.relay.cert")):
    for kind in ("relay", "reverse"):
        for l in (wdir / f"{g}.{kind}.cert").read_text().splitlines():
            pl, sec, old_seed, old_r = ast.literal_eval(l)
            kid = (g, kind, pl, sec)
            if kid in sa6_u or kid in sa35_u: continue
            parts = pl.split()
            pb = parse_s5(" ".join(parts[:5])); pb.halfmove_clock = 0
            for u in [parts[5]] + ([sec] if sec is not None else []): pb.push_uci(u)
            oc = pb.halfmove_clock
            sb = parse_s5(old_seed); sb.halfmove_clock = 0; hr = False
            for u in old_r.split():
                mv = chess.Move.from_uci(u)
                if sb.is_capture(mv) or sb.piece_type_at(mv.from_square) == chess.PAWN: hr = True
                sb.push(mv)
            if hr and sb.halfmove_clock <= oc: u_orig_z += 1
            elif hr:
                u_rem_rst += 1; u_rst_max = max(u_rst_max, sb.halfmove_clock)
            else:
                assert r31.is_mask_nonzero(old_seed)
                sp = old_seed.split()
                if r31.strict_s5_paired(parse_s5(old_seed), sp[0]) != old_seed: u_seed_not_target += 1
                u_rem_nz += 1
                u_nz_mt_max = max(u_nz_mt_max, s5_nz_mt[(sp[0], int(sp[1]))] + len(old_r.split()))
                u_nz_mp_max = max(u_nz_mp_max, s5_nz_mp[(sp[0], int(sp[1]))] + len(old_r.split()))
print(f"  w5ucorner: orig_z={u_orig_z}, sa6={len(sa6_u)}, sa35={len(sa35_u)}, tot_z={u_orig_z+len(sa6_u)+len(sa35_u)}/6565, rem_rst={u_rem_rst} (max={u_rst_max}), rem_nz={u_rem_nz} (mt_max={u_nz_mt_max}, mp_max={u_nz_mp_max}, seed_not_target={u_seed_not_target})")

print("\n=== 9. CHECK br2 (g3/g4) EXACT CLOCK FROM t06_fide_lift ===")
for p in sorted((T06 / "seed_depths").glob("*gb*")) + sorted((T06 / "seed_depths").glob("*br2*")):
    print(f"  {p.name}:")
    print(p.read_text()[:600])
