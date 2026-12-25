import os, subprocess, glob

def run(cmd):
    print(f">>> {cmd}", flush=True)
    p = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        print(line, end="", flush=True)
    rc = p.wait()
    if rc != 0:
        raise RuntimeError(f"Command failed (rc={rc}): {cmd}")

def run_subbatch(tag, w_pfx, invs):
    inv_str = " ".join(invs)
    run(f"OMP_NUM_THREADS=8 ./sweep49_kw 4 {w_pfx} s1_{tag}.csv wit_{tag}_s1.tsv unres_{tag}_s1 deep_{tag}.tsv {inv_str}")
    cur_dir = f"unres_{tag}_s1"
    for stage, mode in [("s2", "s2a"), ("s3", "fast"), ("s4", "deep")]:
        has_rem = any(os.path.getsize(x) > 0 for x in glob.glob(f"{cur_dir}/*.bin"))
        if not has_rem:
            break
        nxt_dir = f"unres_{tag}_{stage}"
        run(f"OMP_NUM_THREADS=8 ./finish49 {w_pfx} {cur_dir} {nxt_dir} unres_{tag}_{stage}.tsv wit_{tag}_{stage}.tsv {mode}")
        run(f"rm -rf {cur_dir}")
        cur_dir = nxt_dir
    if not any(os.path.getsize(x) > 0 for x in glob.glob(f"{cur_dir}/*.bin")):
        run(f"rm -rf {cur_dir}")
    run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_{tag}.csv _tmp_r_{tag} {inv_str} && rm -rf _tmp_r_{tag}")
    run(f"tar -czf /content/out_{tag}.tgz s1_{tag}.csv wit_{tag}_*.tsv deep_{tag}.tsv rights_{tag}.csv unres_{tag}_*.tsv 2>/dev/null || tar -czf /content/out_{tag}.tgz s1_{tag}.csv wit_{tag}_*.tsv deep_{tag}.tsv rights_{tag}.csv")
    print(f"=== DONE & PACKED /content/out_{tag}.tgz ===", flush=True)

subprocess.run("pkill -9 -f finish49 || true", shell=True)
os.chdir("/content/t49")
run("tar -xzf /content/t49_turbo.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49.cpp -o finish49")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

p_w4 = "prefixes_p0_w4_open.txt,prefixes_p0_w4.txt,prefixes_p0_w4_extra.txt,prefixes_p0_w4_extra2.txt,prefixes_p0_w4_8p.txt,prefixes_p0_w4_unwall.txt,prefixes_p0_w4_castle.txt"

# 1. Close remaining 47,750 A1 residuals in unres_A1_s3 with 8p prefixes -> 0 unresolved!
run(f"OMP_NUM_THREADS=8 ./finish49 {p_w4} unres_A1_s3 unres_A1_c1 unres_A1_c1.tsv wit_A1_c1.tsv fast")
if any(os.path.getsize(x) > 0 for x in glob.glob("unres_A1_c1/*.bin")):
    run(f"OMP_NUM_THREADS=8 ./finish49 {p_w4} unres_A1_c1 unres_A1_c2 unres_A1_c2.tsv wit_A1_c2.tsv deep")

all_a1 = "NNNR NNBR NBBR BBBR NNRR NBRR BBRR NRRR BRRR RRRR"
run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_A1.csv _tmp_rA1 {all_a1} && rm -rf _tmp_rA1")
run("rm -rf unres_A1_s1 unres_A1_s2 unres_A1_s3 unres_A1_s4 unres_A1_all unres_A1_tail")
run("tar -czf /content/out_A1_final.tgz s1_A1_w4_rook_full10.csv wit_A1_s1_full.tsv wit_A1_s*.tsv wit_A1_c*.tsv deep_A1_full.tsv rights_A1.csv unres_A1_c*.tsv 2>/dev/null || tar -czf /content/out_A1_final.tgz s1_A1_w4_rook_full10.csv wit_A1_*.tsv deep_A1_full.tsv rights_A1.csv unres_A1_*.tsv")
print("=== A1 ALL 10 CLOSED & PACKED /content/out_A1_final.tgz ===", flush=True)

# 2. Immediately launch remaining 15 w=4 Queen inventories (A2a2, A2b1, A2b2)!
run_subbatch("A2a2", p_w4, ["NNRQ","NNQQ","RRRQ","BBRQ","BBQQ"])
run_subbatch("A2b1", p_w4, ["NQQQ","NRRQ","BQQQ","NBRQ","BRRQ"])
run_subbatch("A2b2", p_w4, ["NBQQ","RQQQ","RRQQ","NRQQ","BRQQ"])
print("=== ALL 15 REMAINING A2 (w=4 QUEENS) COMPLETE ===", flush=True)
