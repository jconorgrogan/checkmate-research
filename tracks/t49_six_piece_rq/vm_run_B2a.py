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
    run(f"rm -rf {cur_dir}")
    run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_{tag}.csv _tmp_r_{tag} {inv_str} && rm -rf _tmp_r_{tag}")
    run(f"tar -czf /content/out_{tag}.tgz s1_{tag}.csv wit_{tag}_*.tsv deep_{tag}.tsv rights_{tag}.csv unres_{tag}_*.tsv 2>/dev/null || tar -czf /content/out_{tag}.tgz s1_{tag}.csv wit_{tag}_*.tsv deep_{tag}.tsv rights_{tag}.csv")
    print(f"=== DONE & PACKED /content/out_{tag}.tgz ===", flush=True)

os.chdir("/content/t49")
run("tar -xzf /content/t49_turbo.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49.cpp -o finish49")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

p_w2 = "prefixes_p0_w2.txt,prefixes_p0_w2_extra.txt,prefixes_p0_w2_unwall.txt,prefixes_p0_w2_castle.txt"
run_subbatch("B2a_NQ", p_w2, ["NQnn","NQnb","NQnr","NQnq","NQbb","NQbr","NQbq","NQrr","NQrq","NQqq"])
run_subbatch("B2a_BQ", p_w2, ["BQnn","BQnb","BQnr","BQnq","BQbb","BQbr","BQbq","BQrr","BQrq","BQqq"])
print("=== ALL B2a (NQ+BQ, 20 invs) COMPLETE ===", flush=True)
