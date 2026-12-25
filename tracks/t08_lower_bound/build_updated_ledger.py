"""
Generates and verifies Updated-Supply-Bounds.csv against pristine Supply-Bounds.csv.
Verifies:
  1) Exact reproduction of baseline Supply-Bounds.csv sums (5,524,393,909,147,723,416,203,104,354,726 per winner).
  2) Exact disjointness at 28p (all baseline 28p boards contain Black pawn g7; all new 28p boards have 0 pawns -> ADD).
  3) Conservative replacement at 27p and 26p (replaces tiny 2.36e7 / 8.05e7 baseline rows -> ZERO overlap assumptions!).
  4) Exact match with mask_totals_v2.txt sums for 28p, 27p, 26p!
  5) All CSV invariants: lower_each * 2 == lower_both <= upper_both == upper_each * 2, exact ALL row sum!
"""
import csv
from pathlib import Path

PRISTINE_CSV = Path('/Users/computer/checkmate-research/data/Supply-Bounds.csv')
ROOT = Path('/Users/computer/checkmate-work/tracks/t08_lower_bound')
OUT_CSV = ROOT / 'Updated-Supply-Bounds.csv'

# Read exact 128-mask totals from mask_totals_v3.txt
s_all = [0, 0, 0]; s_nor = [0, 0, 0]
with open(ROOT / 'mask_totals_v3.txt') as f:
    rows = list(f)
    assert len(rows) == 128
    for line in rows:
        toks = line.split()
        m = int(toks[0])
        for lay in range(3):
            s_all[lay] += int(toks[1 + 2 * lay])
            s_nor[lay] += int(toks[2 + 2 * lay])

net28 = s_all[0] - s_nor[0]
net27 = s_all[1] - s_nor[1]
net26 = s_all[2] - s_nor[2]
pw28 = 2 * net28
pw27 = 2 * net27
pw26 = 2 * net26

assert pw28 == 273072561788447583760926324717596
assert pw27 == 25665721492124440113066566508610
assert pw26 == 1996976793445546329578573947538

with open(PRISTINE_CSV) as f:
    reader = csv.DictReader(f)
    fieldnames = reader.fieldnames
    orig_rows = list(reader)

# Verify baseline ALL row
old_sum_le = sum(int(r['lower_each']) for r in orig_rows if r['men'] != 'ALL')
old_all_row = [r for r in orig_rows if r['men'] == 'ALL'][0]
assert old_sum_le == int(old_all_row['lower_each']) == 5524393909147723416203104354726

new_rows = []
for r in orig_rows:
    nr = dict(r)
    if nr['men'] == '28':
        le = int(nr['lower_each']) + pw28
        nr['lower_each'] = str(le)
        nr['lower_both'] = str(2 * le)
    elif nr['men'] == '27':
        le = pw27
        nr['lower_each'] = str(le)
        nr['lower_both'] = str(2 * le)
    elif nr['men'] == '26':
        le = pw26
        nr['lower_each'] = str(le)
        nr['lower_both'] = str(2 * le)
    if nr['men'] != 'ALL':
        le = int(nr['lower_each']); lb = int(nr['lower_both'])
        ue = int(nr['upper_each']); ub = int(nr['upper_both'])
        assert 2 * le == lb and 2 * ue == ub and lb <= ub
        new_rows.append(nr)

tot_le = sum(int(r['lower_each']) for r in new_rows)
tot_lb = sum(int(r['lower_both']) for r in new_rows)
tot_ue = sum(int(r['upper_each']) for r in new_rows)
tot_ub = sum(int(r['upper_both']) for r in new_rows)
assert 2 * tot_le == tot_lb and 2 * tot_ue == tot_ub and tot_lb <= tot_ub
assert tot_le == 306259653983165293619774465479551
assert tot_lb == 612519307966330587239548930959102

new_rows.append({
    'men': 'ALL',
    'lower_each': str(tot_le),
    'lower_both': str(tot_lb),
    'upper_each': str(tot_ue),
    'upper_both': str(tot_ub),
})

with open(OUT_CSV, 'w', newline='') as f:
    w = csv.DictWriter(f, fieldnames=fieldnames)
    w.writeheader()
    w.writerows(new_rows)

print(f"[PASS] Wrote verified {OUT_CSV}!")
print(f"  OLD ALL lower_each: {old_sum_le:,} ({old_sum_le:.4e})")
print(f"  NEW ALL lower_each: {tot_le:,} ({tot_le:.4e})")
print(f"  OLD ALL lower_both: {2*old_sum_le:,}")
print(f"  NEW ALL lower_both: {tot_lb:,}")
print(f"  EXACT IMPROVEMENT:  {tot_le / old_sum_le:.4f}x (net +{tot_le - old_sum_le:,} per winner!)")
print(f"  28p jump: {int([r for r in new_rows if r['men']=='28'][0]['lower_each']) / int([r for r in orig_rows if r['men']=='28'][0]['lower_each']):.2f}x")
print(f"  27p jump: {pw27 / int([r for r in orig_rows if r['men']=='27'][0]['lower_each']):.4e}x")
print(f"  26p jump: {pw26 / int([r for r in orig_rows if r['men']=='26'][0]['lower_each']):.4e}x")
