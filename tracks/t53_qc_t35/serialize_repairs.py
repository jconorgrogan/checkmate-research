#!/usr/bin/env python3
"""
Pure AST tuple serializer (ZERO chess logic!) to feed all 5,628 repairs (50 new SA-35 + 953 SA-6 w5ucorner + 4,625 SA-6 w5c3)
into our zero-dependency C++20 clean_chess.hpp verifier.
"""
import ast, pathlib

P31 = pathlib.Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality")
T06 = pathlib.Path("/Users/computer/checkmate-work/tracks/t06_fide_lift")
T35 = pathlib.Path("/Users/computer/checkmate-work/tracks/t35_fide31_diam")
OUT = pathlib.Path("/Users/computer/checkmate-work/tracks/t53_qc_t35")

rows = []
# 1. w5c3 (4,625 SA-6)
for l in (T06 / "w5c3_zero_excess_repairs.txt").read_text().splitlines():
    p, a, seed_tok, mvs_s = ast.literal_eval(l)
    # p is "GRP d r u v", a is tuple of UCI strings
    rows.append(("SA6_w5c3", p, " ".join(a), seed_tok, mvs_s))

# 2. w5ucorner (953 SA-6)
for l in (T06 / "w5ucorner_zero_excess_repairs.txt").read_text().splitlines():
    g, kind, pl, sec, seed_tok, mvs_s, oc, nc = ast.literal_eval(l)
    parts = pl.split()
    p = " ".join(parts[:5])
    act = [parts[5]] + ([sec] if sec is not None else [])
    rows.append(("SA6_w5u", p, " ".join(act), seed_tok, mvs_s))

# 3. w5ucorner NEW SA-35 (+50)
for l in (T35 / "w5ucorner_sa35_new_repairs.txt").read_text().splitlines():
    key_id, seed_tok, mvs_s, oc, nc = ast.literal_eval(l)
    g, kind, pl, sec = key_id
    parts = pl.split()
    p = " ".join(parts[:5])
    act = [parts[5]] + ([sec] if sec is not None else [])
    rows.append(("SA35_w5u", p, " ".join(act), seed_tok, mvs_s))

with open(OUT / "repairs_flat.tsv", "w") as f:
    for r in rows:
        f.write("\t".join(r) + "\n")
print(f"Serialized {len(rows)} repairs to repairs_flat.tsv (4625 + 953 + 50 = {4625+953+50})")
