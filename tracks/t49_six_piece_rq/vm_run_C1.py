import os, subprocess, sys

def run(cmd):
    print(f">>> {cmd}", flush=True)
    r = subprocess.run(cmd, shell=True)
    if r.returncode != 0:
        raise RuntimeError(f"Command failed ({r.returncode}): {cmd}")

os.makedirs("/content/t49", exist_ok=True)
os.chdir("/content/t49")
run("tar -xzf /content/t49_bundle.tgz")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_kw.cpp -o sweep49_kw")
run("g++ -std=c++20 -O3 -march=native -fopenmp finish49.cpp -o finish49")
run("g++ -std=c++20 -O3 -march=native -fopenmp sweep49_rights.cpp -o sweep49_rights")

# Batch C1: ALL 24 pawnless w=3 Rook inventories (~2.7B mates!)
ws = ["NNR", "NBR", "BBR", "NRR", "BRR", "RRR"]
bs = ["n", "b", "r", "q"]
invs = " ".join(w + b for w in ws for b in bs)
prefs = "prefixes_p0_w3.txt,prefixes_p0_w3_extra.txt"
run(f"./sweep49_kw 4 {prefs} s1_C1_w3_rook.csv wit_C1_s1.tsv unres_C1_s1 deep_C1.tsv {invs}")
run(f"./finish49 {prefs} unres_C1_s1 unres_C1_s2 unres_C1_s2.tsv wit_C1_s2.tsv s2a")
run("rm -rf unres_C1_s1")
run(f"./finish49 {prefs} unres_C1_s2 unres_C1_s3 unres_C1_s3.tsv wit_C1_s3.tsv fast")
run("rm -rf unres_C1_s2")
run(f"./finish49 {prefs} unres_C1_s3 unres_C1_s4 unres_C1_s4.tsv wit_C1_s4.tsv deep")
run(f"./sweep49_rights rights_C1_w3_rook.csv rights_C1_bin {invs}")
run("tar -czf /content/out_C1.tgz s1_C1_w3_rook.csv wit_C1_*.tsv unres_C1_s4.tsv deep_C1.tsv rights_C1_w3_rook.csv")
print("=== VM2 BATCH C1 COMPLETE ===", flush=True)
