"""SA-43 Cold Adversarial Audit #6:
Exact Number-by-Number Audit of EVERY Table and Claim in reports/t29_16p_intact.md
against raw artifact files in tracks/t29_16p_intact/!
"""
from collections import Counter, defaultdict
from pathlib import Path

assert __debug__

T29 = Path('/Users/computer/checkmate-work/tracks/t29_16p_intact')

# 1) Check ds_postd_v2.log per-class table against t29_16p_intact.md §3.3!
expected_table = {
    'QQ_01':  (27,  7785269900,  8530,    0,    0),
    'QQ_02':  (27,  7785269900, 10251, 1002, 1002),
    'QQ_11':  (13,  1496881970,  3286,  114,  812),
    'QQ_12':  (26,  2993763940,  7976,  690, 2853),
    'QQ_22':  (13,  1496881970,  4742,  448,  448),
    'QBs_02': (27,  3892634950, 10089, 1078, 5900),
    'QBs_12': (26,  2993763940,  8806,  674, 2875),
    'QBs_22': (26,  2993763940, 11217,  448,  448),
    'QBo_20': (27,  7785269900,  9711,    0,    0),
    'QBo_21': (26,  2993763940,  7492,   98,  557),
    'QBo_22': (26,  2993763940,  9097,  448,  448),
    'BB_22':  (13,  1496881970,  4345,    0,    0),
}

grp_cnt = Counter()
tgt_cnt = Counter()
miss_cnt = Counter()
zero_miss_grps = 0
for l in (T29 / 'ds_postd_v2.log').read_text().splitlines():
    cn, d, nf, sd, tg, ms = l.split()
    grp_cnt[cn] += 1
    tgt_cnt[cn] += int(tg)
    miss_cnt[cn] += int(ms)
    if int(ms) == 0: zero_miss_grps += 1

gap_cnt = Counter()
gap_parents = set()
gap_groups = set()
for l in (T29 / 'ds_postd_v2.gap').read_text().splitlines():
    p = l.split()
    gap_cnt[p[0]] += 1
    gap_parents.add(tuple(p[:5]))
    gap_groups.add((p[0], int(p[1])))

cert_cnt = Counter()
for l in (T29 / 'close_ds_5000.cert').read_text().splitlines():
    cn = l.split()[0]
    cert_cnt[cn] += 1

print("=== EXACT PER-CLASS TABLE AUDIT (t29_16p_intact.md §3.3) ===")
for cn, (eg, et, em, egap, ecert) in expected_table.items():
    got = (grp_cnt[cn], tgt_cnt[cn], miss_cnt[cn], gap_cnt[cn], cert_cnt[cn])
    assert got == (eg, et, em, egap, ecert), f"MISMATCH {cn}: got={got} exp={(eg, et, em, egap, ecert)}"
    print(f"  OK {cn:6s}: groups={eg:2d} targets={et:11,d} misses={em:6,d} gaps={egap:4,d} certs={ecert:5,d}")

assert sum(grp_cnt.values()) == 277
assert sum(tgt_cnt.values()) == 46707910260
assert sum(miss_cnt.values()) == 95542
assert sum(gap_cnt.values()) == 5000
assert sum(cert_cnt.values()) == 15343
assert zero_miss_grps == 173, zero_miss_grps
assert len(gap_parents) == 1085, len(gap_parents)
assert len(gap_groups) == 28, len(gap_groups)
print(f"  OK TOTAL: 277 groups ({zero_miss_grps} zero-miss), 46,707,910,260 targets, 95,542 misses,")
print(f"            5,000 gaps ({len(gap_parents)} distinct parents across {len(gap_groups)} groups), 15,343 gap certs!")

# 2) Check 15^8 and displaced 16p arithmetic!
assert 15 ** 8 == 2562890625
assert 181200796875 - 2562890625 == 178637906250
print("  OK ARITHMETIC: 15^8 = 2,562,890,625; displaced 16p = 178,637,906,250!")
print("PASS AUDIT 6: EVERY SINGLE TABLE NUMBER & SUMMARY STATISTIC MATCHES VERBATIM!")
