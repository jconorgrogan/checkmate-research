import os, subprocess, glob

def run(cmd):
    print(f">>> {cmd}", flush=True)
    p = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        print(line, end="", flush=True)
    rc = p.wait()
    if rc != 0:
        raise RuntimeError(f"Command failed (rc={rc}): {cmd}")

os.chdir("/content/t49")
run("tar -xzf /content/t49_turbo.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49.cpp -o finish49")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

p_w4 = "prefixes_p0_w4.txt,prefixes_p0_w4_extra.txt,prefixes_p0_w4_unwall.txt,prefixes_p0_w4_castle.txt"
# Pick latest remaining unres_A1_* directory
cur_dir = None
for cand in ["unres_A1_s4", "unres_A1_s3", "unres_A1_s2", "unres_A1_s1"]:
    if os.path.isdir(cand) and any(os.path.getsize(x) > 0 for x in glob.glob(f"{cand}/*.bin")):
        cur_dir = cand
        break
print("Starting A1 final closure from:", cur_dir, flush=True)
if cur_dir:
    for stage, mode in [("c1", "s2a"), ("c2", "fast"), ("c3", "deep")]:
        if not any(os.path.getsize(x) > 0 for x in glob.glob(f"{cur_dir}/*.bin")):
            break
        nxt_dir = f"unres_A1_{stage}"
        run(f"OMP_NUM_THREADS=8 ./finish49 {p_w4} {cur_dir} {nxt_dir} unres_A1_{stage}.tsv wit_A1_{stage}.tsv {mode}")
        cur_dir = nxt_dir

all_a1 = "NNNR NNBR NBBR BBBR NNRR NBRR BBRR NRRR BRRR RRRR"
run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_A1.csv _tmp_rA1 {all_a1} && rm -rf _tmp_rA1")
run("rm -rf unres_A1_s1 unres_A1_s2 unres_A1_s3 unres_A1_s4 unres_A1_c1 unres_A1_c2 unres_A1_c3")
run("tar -czf /content/out_A1_final.tgz s1_A1_w4_rook.csv wit_A1_*.tsv deep_A1.tsv rights_A1.csv unres_A1_*.tsv 2>/dev/null || tar -czf /content/out_A1_final.tgz s1_A1_w4_rook.csv wit_A1_*.tsv deep_A1.tsv rights_A1.csv")
print("=== A1 ALL 10 CLOSED & PACKED /content/out_A1_final.tgz ===", flush=True)
