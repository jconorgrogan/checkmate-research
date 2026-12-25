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

# Batch A1: ALL 10 pawnless w=4 Rook inventories (~1.61B mates!)
invs = "NNNR NNBR NBBR BBBR NNRR NBRR BBRR NRRR BRRR RRRR"
prefs = "prefixes_p0_w4.txt,prefixes_p0_w4_extra.txt"
run(f"./sweep49_kw 4 {prefs} s1_A1_w4_rook.csv wit_A1_s1.tsv unres_A1_s1 deep_A1.tsv {invs}")
run(f"./finish49 {prefs} unres_A1_s1 unres_A1_s2 unres_A1_s2.tsv wit_A1_s2.tsv s2a")
run("rm -rf unres_A1_s1")
run(f"./finish49 {prefs} unres_A1_s2 unres_A1_s3 unres_A1_s3.tsv wit_A1_s3.tsv fast")
run("rm -rf unres_A1_s2")
run(f"./finish49 {prefs} unres_A1_s3 unres_A1_s4 unres_A1_s4.tsv wit_A1_s4.tsv deep")
run(f"./sweep49_rights rights_A1_w4_rook.csv rights_A1_bin {invs}")
run("tar -czf /content/out_A1.tgz s1_A1_w4_rook.csv wit_A1_*.tsv unres_A1_s4.tsv deep_A1.tsv rights_A1_w4_rook.csv")
print("=== VM1 BATCH A1 COMPLETE ===", flush=True)
