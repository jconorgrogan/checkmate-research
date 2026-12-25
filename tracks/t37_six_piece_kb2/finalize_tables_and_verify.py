import csv

chain_files = [
    "unres1/used_prefixes.txt", "unres2/used_prefixes.txt", "unres3/used_prefixes.txt",
    "unres4/used_prefixes.txt", "unres5/used_prefixes.txt",
    "unres_bp_p3/used_prefixes.txt", "used_bp_clean_final.txt", "used_bp_clean_zero.txt",
    "unres_kpb1/used_prefixes.txt", "unres_kpb2/used_prefixes.txt", "unres_kpb3/used_prefixes.txt",
    "used_kpb_clean_final.txt", "used_kpb_clean_zero.txt",
]
seen = set()
out = []
for fn in chain_files:
    for ln in open(fn):
        toks = ln.strip().split()
        if len(toks) < 2: continue
        mv = " ".join(m.lower() for m in toks[1:])
        if mv not in seen:
            seen.add(mv); out.append(toks[0] + " " + mv)
with open("used_prefixes_clean_chain_all.txt", "w") as f:
    for ln in out: f.write(ln + "\n")
print(f"Exact clean proof chain unique used prefixes across all {len(chain_files)} stages: {len(out)}")

rows = list(csv.DictReader(open("census_kpb36_and_kbb_kbn_exact.csv")))
assert len(rows) == 66
print("\n--- 36 NEW EXACT K+P+B+... ROWS ---")
for r in rows[:36]:
    rt_disp = r['retained_black_rights'] if not r['retained_black_rights'].isdigit() else f"{int(r['retained_black_rights']):,}"
    print(f"| `{r['inventory']}` | {int(r['geom_placement']):,} | {int(r['static_excl']):,} | {int(r['fail1']):,} | {int(r['fail2']):,} | {int(r['fail3']):,} | {int(r['fail4']):,} | {int(r['fail5']):,} | **{int(r['exact_boards_per_winner']):,}** | **{int(r['exact_boards_both_colors']):,}** | {rt_disp} |")

print("\n--- 15 K+BB vs K+2 CROSS-CHECK ROWS ---")
t_bb = [0]*9
for r in rows[36:51]:
    vals = [int(r['geom_placement']), int(r['static_excl']), int(r['fail1']), int(r['fail2']), int(r['fail3']),
            int(r['exact_boards_per_winner']), int(r['kbb_opp_color_boards']), int(r['kbb_same_color_boards']), int(r['retained_black_rights'])]
    for i, v in enumerate(vals): t_bb[i] += v
    print(f"| `{r['inventory']}` | {vals[0]:,} | {vals[1]:,} | {vals[2]:,} | {vals[3]:,} | {vals[4]:,} | **{vals[5]:,}** | {vals[6]:,} | {vals[7]:,} | {vals[8]:,} | {int(r['sa16_diff'])} |")
print(f"| **Subtotal `K+BB vs K+2`** | **{t_bb[0]:,}** | **{t_bb[1]:,}** | **{t_bb[2]:,}** | **{t_bb[3]:,}** | **{t_bb[4]:,}** | **{t_bb[5]:,}** | **{t_bb[6]:,}** | **{t_bb[7]:,}** | **{t_bb[8]:,}** | **0** |")

print("\n--- 15 K+NB vs K+2 CROSS-CHECK ROWS ---")
t_bn = [0]*7
for r in rows[51:66]:
    vals = [int(r['geom_placement']), int(r['static_excl']), int(r['fail1']), int(r['fail2']), int(r['fail3']),
            int(r['exact_boards_per_winner']), int(r['retained_black_rights'])]
    for i, v in enumerate(vals): t_bn[i] += v
    print(f"| `{r['inventory']}` | {vals[0]:,} | {vals[1]:,} | {vals[2]:,} | {vals[3]:,} | {vals[4]:,} | **{vals[5]:,}** | {vals[6]:,} | {int(r['sa16_diff'])} |")
print(f"| **Subtotal `K+NB vs K+2`** | **{t_bn[0]:,}** | **{t_bn[1]:,}** | **{t_bn[2]:,}** | **{t_bn[3]:,}** | **{t_bn[4]:,}** | **{t_bn[5]:,}** | **{t_bn[6]:,}** | **0** |")
