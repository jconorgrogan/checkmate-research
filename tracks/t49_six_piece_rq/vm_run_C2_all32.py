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
run("rm -rf unres_C1_* _dbg_u _dbg2_u")

all_c1 = "NNRn NNRb NNRr NNRq NBRn NBRb NBRr NBRq BBRn BBRb BBRr BBRq NRRn NRRb NRRr NRRq BRRn BRRb BRRr BRRq RRRn RRRb RRRr RRRq"
run(f"OMP_NUM_THREADS=8 ./sweep49_rights /content/rights_C1.csv _tmp_rC1 {all_c1} && rm -rf _tmp_rC1")

p_w3 = "prefixes_p0_w3_open.txt,prefixes_p0_w3_bv.txt,prefixes_p0_w3.txt,prefixes_p0_w3_extra.txt,prefixes_p0_w3_extra2.txt,prefixes_p0_w3_8p.txt,prefixes_p0_w3_8p2.txt,prefixes_p0_w3_unwall.txt,prefixes_p0_w3_castle.txt,prefixes_p0_w3_castle_sac.txt"

# Run ALL 32 remaining w=3 Queen inventories in clean 4-inv checkpoints!
run_subbatch("C2_NBQ", p_w3, ["NBQn","NBQb","NBQr","NBQq"])
run_subbatch("C2_QQQ", p_w3, ["QQQn","QQQb","QQQr","QQQq"])
run_subbatch("C2_NRQ", p_w3, ["NRQn","NRQb","NRQr","NRQq"])
run_subbatch("C2_NQQ", p_w3, ["NQQn","NQQb","NQQr","NQQq"])
run_subbatch("C2_BRQ", p_w3, ["BRQn","BRQb","BRQr","BRQq"])
run_subbatch("C2_BQQ", p_w3, ["BQQn","BQQb","BQQr","BQQq"])
run_subbatch("C2_RRQ", p_w3, ["RRQn","RRQb","RRQr","RRQq"])
run_subbatch("C2_RQQ", p_w3, ["RQQn","RQQb","RQQr","RQQq"])
print("=== ALL 32 REMAINING C2 (w=3 QUEENS) COMPLETE ===", flush=True)
