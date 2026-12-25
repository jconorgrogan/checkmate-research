import os, subprocess, sys

def run(cmd):
    print(f">>> {cmd}", flush=True)
    r = subprocess.run(cmd, shell=True)
    if r.returncode != 0:
        print(f"FAILED rc={r.returncode}: {cmd}", flush=True)
        sys.exit(r.returncode)

os.chdir("/content/t49")
run("tar -xzf /content/t49_turbo_v2.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49_v3.cpp -o finish49_v3")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

PFX4 = ",".join([
    "prefixes_p0_w4_open_v2.txt",
    "prefixes_p0_w4_bv.txt",
    "prefixes_p0_w4.txt",
    "prefixes_p0_w4_extra.txt",
    "prefixes_p0_w4_extra2.txt",
    "prefixes_p0_w4_8p.txt",
    "prefixes_p0_w4_8p2.txt",
    "prefixes_p0_w4_8p3.txt",
    "prefixes_p0_w4_8p4.txt",
    "prefixes_p0_w4_pp.txt",
    "prefixes_p0_w4_unwall.txt",
    "prefixes_p0_w4_castle.txt",
    "prefixes_p0_w4_castle_sac.txt",
])

def finish_and_pack(tag, invs):
    run(f"rm -rf unres_{tag}_s1b unres_{tag}_s2 unres_{tag}_s3 unres_{tag}_s4")
    run(f"OMP_NUM_THREADS=8 ./finish49_v3 {PFX4} unres_{tag}_s1 unres_{tag}_s1b unres_{tag}_s1b.tsv wit_{tag}_s1b.tsv s2fast")
    run(f"rm -rf unres_{tag}_s1")
    run(f"OMP_NUM_THREADS=8 ./finish49_v3 {PFX4} unres_{tag}_s1b unres_{tag}_s2 unres_{tag}_s2.tsv wit_{tag}_s2.tsv s2a")
    run(f"rm -rf unres_{tag}_s1b")
    run(f"OMP_NUM_THREADS=8 ./finish49_v3 {PFX4} unres_{tag}_s2 unres_{tag}_s3 unres_{tag}_s3.tsv wit_{tag}_s3.tsv fast")
    run(f"rm -rf unres_{tag}_s2")
    has_s3 = os.path.isdir(f"unres_{tag}_s3") and any(
        os.path.getsize(os.path.join(f"unres_{tag}_s3", fn)) > 0
        for fn in os.listdir(f"unres_{tag}_s3") if fn.endswith(".bin")
    )
    if has_s3:
        run(f"OMP_NUM_THREADS=8 ./finish49_v3 {PFX4} unres_{tag}_s3 unres_{tag}_s4 unres_{tag}_s4.tsv wit_{tag}_s4.tsv ultra")
    run(f"rm -rf unres_{tag}_s3")
    inv_str = " ".join(invs)
    run(f"OMP_NUM_THREADS=8 ./sweep49_rights rights_{tag}.csv _tmp_r_{tag} {inv_str} && rm -rf _tmp_r_{tag}")
    run(f"tar -czf /content/out_{tag}.tgz s1_{tag}.csv wit_{tag}_*.tsv deep_{tag}.tsv rights_{tag}.csv unres_{tag}_*.tsv 2>/dev/null || tar -czf /content/out_{tag}.tgz s1_{tag}.csv wit_{tag}_*.tsv deep_{tag}.tsv rights_{tag}.csv")
    print(f"=== DONE & PACKED /content/out_{tag}.tgz ===", flush=True)

# 1. Finish A2a2 immediately from ALREADY-COMPUTED unres_A2a2_s1!
if os.path.isdir("unres_A2a2_s1"):
    finish_and_pack("A2a2", ["NNRQ", "NNQQ", "RRRQ", "BBRQ", "BBQQ"])

# 2. Run A2b1 and A2b2 with 100% fixed open_v2 + full PFX4!
for tag, invs in [
    ("A2b1", ["NQQQ", "NRRQ", "BQQQ", "NBRQ", "BRRQ"]),
    ("A2b2", ["NBQQ", "RQQQ", "RRQQ", "NRQQ", "BRQQ"]),
]:
    inv_str = " ".join(invs)
    run(f"OMP_NUM_THREADS=8 ./sweep49_kw 4 {PFX4} s1_{tag}.csv wit_{tag}_s1.tsv unres_{tag}_s1 deep_{tag}.tsv {inv_str}")
    finish_and_pack(tag, invs)

print("=== ALL VM1 A2a2 + A2b1 + A2b2 COMPLETE ===", flush=True)
