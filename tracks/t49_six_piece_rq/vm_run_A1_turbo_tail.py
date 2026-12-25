import os, subprocess, glob, shutil

def run(cmd):
    print(f">>> {cmd}", flush=True)
    p = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        print(line, end="", flush=True)
    rc = p.wait()
    if rc != 0:
        raise RuntimeError(f"Command failed (rc={rc}): {cmd}")

# Kill any leftover sweep49_kw from previous interrupted cell!
subprocess.run("pkill -9 -f sweep49_kw || true", shell=True)
os.chdir("/content/t49")
run("tar -xzf /content/t49_turbo.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49.cpp -o finish49")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

# See which A1 inventories already finished in s1_A1_w4_rook.csv
all_a1 = ["NNNR","NNBR","NBBR","BBBR","NNRR","NBRR","BBRR","NRRR","BRRR","RRRR"]
done_rows = {}
hdr = None
if os.path.exists("s1_A1_w4_rook.csv"):
    with open("s1_A1_w4_rook.csv") as f:
        for i, ln in enumerate(f):
            ln = ln.strip()
            if not ln: continue
            if i == 0: hdr = ln; continue
            inv = ln.split(",")[0]
            done_rows[inv] = ln

todo = [x for x in all_a1 if x not in done_rows]
print(f"A1 already done ({len(done_rows)}): {sorted(done_rows.keys())}; todo ({len(todo)}): {todo}", flush=True)

p_w4 = "prefixes_p0_w4_open.txt,prefixes_p0_w4.txt,prefixes_p0_w4_extra.txt,prefixes_p0_w4_extra2.txt,prefixes_p0_w4_unwall.txt,prefixes_p0_w4_castle.txt"
if todo:
    run(f"OMP_NUM_THREADS=8 ./sweep49_kw 4 {p_w4} s1_A1_tail.csv wit_A1_tail.tsv unres_A1_tail deep_A1_tail.tsv {' '.join(todo)}")
    with open("s1_A1_tail.csv") as f:
        for i, ln in enumerate(f):
            ln = ln.strip()
            if not ln: continue
            if i == 0: hdr = ln; continue
            done_rows[ln.split(",")[0]] = ln

assert len(done_rows) == 10, f"Missing A1 rows: {set(all_a1) - set(done_rows)}"
with open("s1_A1_w4_rook_full10.csv", "w") as out:
    out.write(hdr + "\n")
    for inv in all_a1:
        out.write(done_rows[inv] + "\n")

os.makedirs("unres_A1_all", exist_ok=True)
for inv in all_a1:
    # Prefer tail .bin if in todo, else s1 .bin
    src = f"unres_A1_tail/{inv}.bin" if inv in todo else f"unres_A1_s1/{inv}.bin"
    if os.path.exists(src) and os.path.getsize(src) > 0:
        shutil.copy2(src, f"unres_A1_all/{inv}.bin")

with open("wit_A1_s1_full.tsv", "w") as out:
    for fn in ["wit_A1_s1.tsv", "wit_A1_tail.tsv"]:
        if os.path.exists(fn): out.write(open(fn).read())
with open("deep_A1_full.tsv", "w") as out:
    for fn in ["deep_A1.tsv", "deep_A1_tail.tsv"]:
        if os.path.exists(fn): out.write(open(fn).read())

cur_dir = "unres_A1_all"
for stage, mode in [("s2", "s2a"), ("s3", "fast"), ("s4", "deep")]:
    if not any(os.path.getsize(x) > 0 for x in glob.glob(f"{cur_dir}/*.bin")):
        break
    nxt_dir = f"unres_A1_{stage}"
    run(f"OMP_NUM_THREADS=8 ./finish49 {p_w4} {cur_dir} {nxt_dir} unres_A1_{stage}.tsv wit_A1_{stage}.tsv {mode}")
    run(f"rm -rf {cur_dir}")
    cur_dir = nxt_dir

run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_A1.csv _tmp_rA1 {' '.join(all_a1)} && rm -rf _tmp_rA1")
run("rm -rf unres_A1_s1 unres_A1_tail")
run("tar -czf /content/out_A1_final.tgz s1_A1_w4_rook_full10.csv wit_A1_s1_full.tsv wit_A1_s*.tsv deep_A1_full.tsv rights_A1.csv unres_A1_s*.tsv 2>/dev/null || tar -czf /content/out_A1_final.tgz s1_A1_w4_rook_full10.csv wit_A1_*.tsv deep_A1_full.tsv rights_A1.csv")
print("=== A1 ALL 10 CLOSED & PACKED /content/out_A1_final.tgz ===", flush=True)
