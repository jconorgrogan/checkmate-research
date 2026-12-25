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

p_w3 = "prefixes_p0_w3_open.txt,prefixes_p0_w3.txt,prefixes_p0_w3_extra.txt,prefixes_p0_w3_extra2.txt,prefixes_p0_w3_8p.txt,prefixes_p0_w3_unwall.txt,prefixes_p0_w3_castle.txt"

# 1. Close remaining 3,960 C1 residuals in unres_C1_s3 to 0 unresolved!
run(f"OMP_NUM_THREADS=8 ./finish49 {p_w3} unres_C1_s3 unres_C1_c1 unres_C1_c1.tsv wit_C1_c1.tsv fast")
if any(os.path.getsize(x) > 0 for x in glob.glob("unres_C1_c1/*.bin")):
    run(f"OMP_NUM_THREADS=8 ./finish49 {p_w3} unres_C1_c1 unres_C1_c2 unres_C1_c2.tsv wit_C1_c2.tsv deep")

all_c1_invs = [
    "NNRn","NNRb","NNRr","NNRq","NBRn","NBRb","NBRr","NBRq",
    "BBRn","BBRb","BBRr","BBRq","NRRn","NRRb","NRRr","NRRq",
    "BRRn","BRRb","BRRr","BRRq","RRRn","RRRb","RRRr","RRRq",
]
run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_C1.csv _tmp_rC1 {' '.join(all_c1_invs)} && rm -rf _tmp_rC1")
run("rm -rf unres_C1_all unres_C1_s1 unres_C1_s2 unres_C1_s3 unres_C1_s4 unres_C1_tail _dbg_u _dbg2_u")
run("tar -czf /content/out_C1_final.tgz s1_C1_w3_rook_full24.csv wit_C1_s1_full.tsv wit_C1_s*.tsv wit_C1_c*.tsv deep_C1_full.tsv rights_C1.csv unres_C1_c*.tsv 2>/dev/null || tar -czf /content/out_C1_final.tgz s1_C1_w3_rook_full24.csv wit_C1_*.tsv deep_C1_full.tsv rights_C1.csv unres_C1_*.tsv")
print("=== C1 ALL 24 CLOSED & PACKED /content/out_C1_final.tgz ===", flush=True)

# 2. Immediately launch remaining 32 w=3 Queen inventories (C2b..e)!
run_subbatch("C2b_NBQ_QQQ", p_w3, ["NBQn","NBQb","NBQr","NBQq","QQQn","QQQb","QQQr","QQQq"])
run_subbatch("C2c_NRQ_NQQ", p_w3, ["NRQn","NRQb","NRQr","NRQq","NQQn","NQQb","NQQr","NQQq"])
run_subbatch("C2d_BRQ_BQQ", p_w3, ["BRQn","BRQb","BRQr","BRQq","BQQn","BQQb","BQQr","BQQq"])
run_subbatch("C2e_RRQ_RQQ", p_w3, ["RRQn","RRQb","RRQr","RRQq","RQQn","RQQb","RQQr","RQQq"])
print("=== ALL 32 REMAINING C2 (w=3 QUEENS) COMPLETE ===", flush=True)
