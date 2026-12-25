import os, subprocess, sys, shutil, glob

def run(cmd):
    print(f">>> {cmd}", flush=True)
    p = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        print(line, end="", flush=True)
    rc = p.wait()
    if rc != 0:
        raise RuntimeError(f"Command failed (rc={rc}): {cmd}")

os.makedirs("/content/t49", exist_ok=True)
os.chdir("/content/t49")
run("tar -xzf /content/t49_upd.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49.cpp -o finish49")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

# 1. Run remaining 8 C1 inventories (BRRn..RRRq) with fast-fail sweep49_kw + full prefix book incl. castle!
p_all = "prefixes_p0_w3.txt,prefixes_p0_w3_extra.txt,prefixes_p0_w3_unwall.txt,prefixes_p0_w3_castle.txt"
tail_invs = "BRRn BRRb BRRr BRRq RRRn RRRb RRRr RRRq"
run(f"OMP_NUM_THREADS=8 ./sweep49_kw 4 {p_all} s1_C1_tail.csv wit_C1_tail.tsv unres_C1_tail deep_C1_tail.tsv {tail_invs}")

# 2. Merge all 24 C1 CSVs (14 in s1_C1_w3_rook.csv + NRRr in _dbg.csv + NRRq in _dbg2.csv + 8 in s1_C1_tail.csv)
all_c1_invs = [
    "NNRn","NNRb","NNRr","NNRq","NBRn","NBRb","NBRr","NBRq",
    "BBRn","BBRb","BBRr","BBRq","NRRn","NRRb","NRRr","NRRq",
    "BRRn","BRRb","BRRr","BRRq","RRRn","RRRb","RRRr","RRRq",
]
rows = {}
hdr = None
for fn in ["s1_C1_w3_rook.csv", "_dbg.csv", "_dbg2.csv", "s1_C1_tail.csv"]:
    if not os.path.exists(fn): continue
    with open(fn) as f:
        for i, ln in enumerate(f):
            ln = ln.strip()
            if not ln: continue
            if i == 0: hdr = ln; continue
            inv = ln.split(",")[0]
            rows[inv] = ln
assert len(rows) == 24, f"Expected 24 C1 rows, got {len(rows)}: {sorted(rows.keys())}"
with open("s1_C1_w3_rook_full24.csv", "w") as out:
    out.write(hdr + "\n")
    for inv in all_c1_invs:
        out.write(rows[inv] + "\n")
print("=== MERGED 24/24 C1 CSV ===", flush=True)

# Merge residual .bin directories cleanly into unres_C1_all
os.makedirs("unres_C1_all", exist_ok=True)
for d in ["unres_C1_s1", "_dbg_u", "_dbg2_u", "unres_C1_tail"]:
    if not os.path.isdir(d): continue
    for fp in glob.glob(f"{d}/*.bin"):
        shutil.copy2(fp, "unres_C1_all/" + os.path.basename(fp))

# Merge stage-1 witnesses & deep exclusions
with open("wit_C1_s1_full.tsv", "w") as out:
    for fn in ["wit_C1_s1.tsv", "_dbg_w.tsv", "_dbg2_w.tsv", "wit_C1_tail.tsv"]:
        if os.path.exists(fn):
            out.write(open(fn).read())
with open("deep_C1_full.tsv", "w") as out:
    for fn in ["deep_C1.tsv", "_dbg_d.tsv", "_dbg2_d.tsv", "deep_C1_tail.tsv"]:
        if os.path.exists(fn):
            out.write(open(fn).read())

# 3. Stage-2 closure to 0 unresolved!
run(f"OMP_NUM_THREADS=8 ./finish49 {p_all} unres_C1_all unres_C1_s2 unres_C1_s2.tsv wit_C1_s2.tsv s2a")
if os.path.getsize("unres_C1_s2.tsv") > 0 or any(os.path.getsize(x) > 0 for x in glob.glob("unres_C1_s2/*.bin")):
    run(f"OMP_NUM_THREADS=8 ./finish49 {p_all} unres_C1_s2 unres_C1_s3 unres_C1_s3.tsv wit_C1_s3.tsv fast")
    if os.path.getsize("unres_C1_s3.tsv") > 0 or any(os.path.getsize(x) > 0 for x in glob.glob("unres_C1_s3/*.bin")):
        run(f"OMP_NUM_THREADS=8 ./finish49 {p_all} unres_C1_s3 unres_C1_s4 unres_C1_s4.tsv wit_C1_s4.tsv deep")

# 4. Retained castling-rights (rights in 1..15) scan across all 24 C1 inventories!
run(f"OMP_NUM_THREADS=8 ./sweep49_rights 4 rights_C1.csv rights_C1_pos.tsv {' '.join(all_c1_invs)}")

# 5. Bundle clean outputs (no huge intermediate .bin dirs!)
run("tar -czf /content/out_C1.tgz s1_C1_w3_rook_full24.csv wit_C1_s1_full.tsv wit_C1_s2.tsv wit_C1_s3.tsv wit_C1_s4.tsv deep_C1_full.tsv unres_C1_s2.tsv unres_C1_s3.tsv unres_C1_s4.tsv rights_C1.csv rights_C1_pos.tsv 2>/dev/null || tar -czf /content/out_C1.tgz s1_C1_w3_rook_full24.csv wit_C1_*.tsv deep_C1_full.tsv unres_C1_s*.tsv rights_C1.csv rights_C1_pos.tsv")
print("=== VM2 C1 ALL 24 DONE ===", flush=True)
