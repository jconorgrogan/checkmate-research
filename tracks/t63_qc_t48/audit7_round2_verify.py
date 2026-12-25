#!/usr/bin/env python3
"""SA-63 Audit 7 (Round-2 Cold Verification of SA-48 Rev. 2 Remediation):
1. SHA256SUMS (44/44 OK), Report Section-7 44-hash cross-check, pristine check.py (exit 0).
2. `-DNDEBUG` strict compile rejection on all 7/7 C++20 files.
3. Pure-Python base-2^80 polynomial recount of ALL 9/9 exported `.tdd` files (including `open_iiipred_qb_home`).
4. Automated prose scan of `t48_30p_15_16_closer.md` and `compute_t48_bounds.py` for residual Rev. 1 overclaims.
5. Fresh un-instrumented `-UNDEBUG` (4 threads) clean-room compilation & execution of ALL 4 patched solvers
   (`close_b2_286`, `prove_3b_postd_v2`, `prove_3c_dbl_home_uu`, `prove_3e_dbl_home_ul`) verifying exact match
   against SA-48's logged Rev. 2 `.log` files.
6. Re-execution of heavily instrumented `audit4` domain validators on live Rev. 2 sources verifying:
   `castling=0, w4_bad_dom=0, w4_bad_raw=0, w4_MISSED_VLEFT=0, p31_bad_fam=0, p31_bad_frame=0, p31_occ_org_ge40=0`.
"""
assert __debug__
import os, re, subprocess, time
from pathlib import Path

T48 = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
OUT = Path("/Users/computer/checkmate-work/tracks/t63_qc_t48")
REP = Path("/Users/computer/checkmate-work/reports/t48_30p_15_16_closer.md")

CXXFLAGS = [
    "clang++", "-std=c++20", "-O3", "-UNDEBUG",
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include",
    "-L/opt/homebrew/opt/libomp/lib", "-lomp",
]

print("=" * 80)
print("ROUND-2 CHECK 1: SHA256SUMS (44/44), REPORT MANIFEST MATCH, & PRISTINE ARCHIVE")
print("=" * 80)
res_sha = subprocess.run(["shasum", "-a", "256", "-c", "SHA256SUMS"], cwd=T48, capture_output=True, text=True)
assert res_sha.returncode == 0, f"SHA256SUMS FAILED:\n{res_sha.stdout}\n{res_sha.stderr}"
sha_lines = [ln.strip() for ln in (T48 / "SHA256SUMS").read_text().splitlines() if ln.strip()]
assert len(sha_lines) == 44, f"Expected 44 entries in SHA256SUMS, got {len(sha_lines)}"
sha_map = {}
for ln in sha_lines:
    h, fn = ln.split(None, 1)
    sha_map[fn.strip()] = h.strip()
print(f"SHA256SUMS: {len(sha_map)}/44 OK")

rep_text = REP.read_text()
rep_hashes = dict(re.findall(r"\| \[([^\]]+)\]\(file:///Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/\1\) \| [^|]+ \| `([0-9a-f]{64})` \|", rep_text))
assert len(rep_hashes) == 44, f"Expected 44 hashes in report Section 7, found {len(rep_hashes)}"
mismatches = [(fn, rep_hashes.get(fn), sha_map.get(fn)) for fn in sha_map if rep_hashes.get(fn) != sha_map[fn]]
assert not mismatches, f"Report Section 7 hash mismatches: {mismatches}"
print("Report Section 7 manifest hashes: 44/44 exact bit-for-bit match to SHA256SUMS!")

res_chk = subprocess.run(["python3", "/Users/computer/checkmate-research/check.py"], capture_output=True, text=True)
assert res_chk.returncode == 0, f"check.py FAILED:\n{res_chk.stdout}\n{res_chk.stderr}"
print("check.py: exit 0 (" + " | ".join(res_chk.stdout.strip().splitlines()) + ")")

print("\n" + "=" * 80)
print("ROUND-2 CHECK 2: `-DNDEBUG` STRICT COMPILE REJECTION (7/7 C++20 FILES)")
print("=" * 80)
cpp_files = sorted(T48.glob("*.cpp"))
assert len(cpp_files) == 7
for cf in cpp_files:
    r = subprocess.run(
        ["clang++", "-std=c++20", "-fsyntax-only", "-DNDEBUG", "-I/Users/computer/checkmate-work/include", str(cf)],
        capture_output=True, text=True
    )
    assert r.returncode != 0 and ("#error" in r.stderr or "Assertions" in r.stderr), f"-DNDEBUG NOT rejected in {cf.name}!"
    print(f"  {cf.name:30s}: REJECTED -DNDEBUG (OK)")

print("\n" + "=" * 80)
print("ROUND-2 CHECK 3: INDEPENDENT BASE-2^80 POLYNOMIAL RECOUNT OF ALL 9/9 .tdd FILES")
print("=" * 80)
def poly_recount(tdd_path: Path):
    with tdd_path.open() as f:
        hdr = list(map(int, next(f).split()))
        assert len(hdr) == 3 and hdr[0] == 48 and hdr[2] == 1
        nodes = hdr[1]
        values = [0, 1]
        depth = [48, 48]
        for i in range(2, nodes):
            h, a, b, cc = map(int, next(f).split())
            assert all(0 <= j < i and (j == 0 or depth[j] == 1 + h) for j in (a, b, cc))
            values.append(values[a] + ((values[b] + values[cc]) << 80))
            depth.append(h)
        *_, root = map(int, next(f).split())
        assert depth[root] == 0 and not f.read().strip()
        poly = values[root]
        mask = (1 << 80) - 1
        hist = [(poly >> (80 * k)) & mask for k in range(17)]
        assert (poly >> (80 * 17)) == 0
        return nodes, sum(hist), hist

expected_tdds = {
    "tdd_baseline_t32.tdd":        (3247, 163566415625, 285862500, 4914056250, 38578575000, 119787921875),
    "tdd_pre_t48_t29_t31_t32.tdd": (1390,  96583218750,  30375000, 1089281250, 18235125000,  77228437500),
    "tdd_closed_b2_286.tdd":       (1050,  23613609375,  30375000,  753890625,  6237000000,  16592343750),
    "tdd_closed_3b_18.tdd":        ( 395,  10206000000,         0,          0,  1458000000,   8748000000),
    "tdd_closed_3c_dbl_home_UU.tdd":(367,   7938000000,         0,  162000000,  1944000000,   5832000000),
    "tdd_closed_3e_dbl_home_UL.tdd":(539,  10333828125,         0,  173390625,  2217375000,   7943062500),
    "tdd_closed_ALL_t48_nonB1.tdd":(1261,  51931968750,  30375000, 1089281250, 11856375000,  38955937500),
    "tdd_post_t48_global.tdd":     ( 539,  44651250000,         0,          0,  6378750000,  38272500000),
    "tdd_open_iiipred_qb_home.tdd":( 291,  12757500000,         0,          0,  1822500000,  10935000000),
}
tdd_files = sorted(p.name for p in T48.glob("*.tdd"))
assert tdd_files == sorted(expected_tdds.keys()), f"Unexpected .tdd set: {tdd_files}"
for fn, (en, etot, e13, e14, e15, e16) in expected_tdds.items():
    n, tot, hist = poly_recount(T48 / fn)
    assert n == en and tot == etot and sum(hist[:13]) == 0 and (hist[13], hist[14], hist[15], hist[16]) == (e13, e14, e15, e16), (
        f"Mismatch on {fn}: got {(n, tot, hist[13:])}"
    )
    print(f"  {fn:34s}: nodes={n:4d} TOTAL={tot:15,d} 0..14p={sum(hist[:15]):13,d} 15p={hist[15]:14,d} 16p={hist[16]:15,d} OK")

# Verify words_open_iiipred_qb_home.txt == T32's tdd_iiipred_whatif_oxo_only.txt (256 words)
w_open = set((T48 / "words_open_iiipred_qb_home.txt").read_text().splitlines())
w_t32_oxo = set(Path("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/tdd_iiipred_whatif_oxo_only.txt").read_text().splitlines())
assert len(w_open) == 256 and w_open == w_t32_oxo
print("  words_open_iiipred_qb_home.txt: exact 256-word match to t32/tdd_iiipred_whatif_oxo_only.txt!")

print("\n" + "=" * 80)
print("ROUND-2 CHECK 4: PROSE & CODE OVERCLAIM SCAN (ZERO REV-1 REGRESSION)")
print("=" * 80)
banned_phrases = [
    "Complete Non-Branch-I Closure",
    "100.000% of ALL remaining non-Branch-I",
    "100% of all non-Branch-I",
    "100.000% of the remaining",
    "SA-30 owns `Q/B",
    "intentionally left to SA-30",
    "remaining = 100% Branch I",
]
for target_p in [REP, T48 / "compute_t48_bounds.py", T48 / "t48_bounds.log"]:
    txt = target_p.read_text()
    for bp in banned_phrases:
        assert bp.lower() not in txt.lower(), f"BANNED OVERCLAIM '{bp}' STILL PRESENT IN {target_p.name}!"
print("  All 3 files (`t48_30p_15_16_closer.md`, `compute_t48_bounds.py`, `t48_bounds.log`): 0 banned Rev-1 overclaims!")

print("\n" + "=" * 80)
print("ROUND-2 CHECK 5: FRESH UN-INSTRUMENTED -UNDEBUG REBUILD & EXACT LOG MATCH (4 THREADS)")
print("=" * 80)
env4 = dict(os.environ, OMP_NUM_THREADS="4")
solvers = [
    ("close_b2_286.cpp", "b2_286.log"),
    ("prove_3b_postd_v2.cpp", "3b_postd_v2.log"),
    ("prove_3c_dbl_home_uu.cpp", "3c_dbl_home_uu.log"),
    ("prove_3e_dbl_home_ul.cpp", "3e_dbl_home_ul.log"),
]
for cpp_name, log_name in solvers:
    src = (T48 / cpp_name).read_text()
    # Confirm patched lines are present verbatim!
    if cpp_name == "close_b2_286.cpp":
        assert "(Z == 13 && tl != 0)" in src
    elif cpp_name == "prove_3b_postd_v2.cpp":
        assert "if (d2 == 37 && J.tu != 0 && ((raw2 / 625) & 1)) raw2 -= 625;" in src
        assert "+= 625" not in src
    elif cpp_name == "prove_3c_dbl_home_uu.cpp":
        assert "if (d2 == 37 && J.tu != 0 && ((raw2 / 625) & 1)) raw2 -= 625;" in src
        assert "+= 625" not in src
        assert "~bit(J.X2)" in src and "~bit(55)" in src
    elif cpp_name == "prove_3e_dbl_home_ul.cpp":
        assert "(ixl >= 0 && u == ixl)" in src and "(ih7 >= 0 && u == ih7)" in src
    # Compile isolated copy in OUT (cap internal omp_set_num_threads to 4 to respect hardware rule)
    src4 = re.sub(r"omp_set_num_threads\(\d+\);", "omp_set_num_threads(4);", src)
    iso_cpp = OUT / f"r2_clean_{cpp_name}"
    iso_exe = OUT / f"r2_clean_{cpp_name[:-4]}"
    iso_cpp.write_text(src4)
    t0 = time.time()
    subprocess.run(CXXFLAGS + [str(iso_cpp), "-o", str(iso_exe)], check=True)
    res = subprocess.run([str(iso_exe)], env=env4, capture_output=True, text=True)
    dt = time.time() - t0
    assert res.returncode == 0, f"{cpp_name} FAILED (rc={res.returncode}):\n{res.stdout}\n{res.stderr}"
    logged = (T48 / log_name).read_text().strip()
    got = res.stdout.strip()
    assert got == logged, f"STDOUT MISMATCH vs {log_name}!\n--- GOT ---\n{got}\n--- LOG ---\n{logged}"
    print(f"  {cpp_name:28s}: exit=0 ({dt:.2f}s) EXACT BIT-FOR-BIT MATCH to {log_name}!")

print("\n" + "=" * 80)
print("ROUND-2 CHECK 6: INSTRUMENTED DOMAIN AUDIT (`audit4_deep_solvers.py`) ON LIVE REV. 2 SOURCES")
print("=" * 80)
# Run updated audit4 against live Rev. 2 sources (patching omp_set_num_threads regex-safely)
a4_src = (OUT / "audit4_deep_solvers.py").read_text()
# In case SA-48 changed omp_set_num_threads(6) -> (4), make audit4 accept either 4 or 6!
a4_r2 = a4_src.replace(
    'assert "omp_set_num_threads(6);" in s_b2\ns_b2 = s_b2.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")',
    's_b2 = __import__("re").sub(r"omp_set_num_threads\\(\\d+\\);", "omp_set_num_threads(4);", s_b2)'
).replace(
    'assert "omp_set_num_threads(6);" in s_3b\ns_3b = s_3b.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")',
    's_3b = __import__("re").sub(r"omp_set_num_threads\\(\\d+\\);", "omp_set_num_threads(4);", s_3b)'
).replace(
    'assert "omp_set_num_threads(6);" in s_3c\ns_3c = s_3c.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")',
    's_3c = __import__("re").sub(r"omp_set_num_threads\\(\\d+\\);", "omp_set_num_threads(4);", s_3c)'
).replace(
    'assert "omp_set_num_threads(6);" in s_3e\ns_3e = s_3e.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")',
    's_3e = __import__("re").sub(r"omp_set_num_threads\\(\\d+\\);", "omp_set_num_threads(4);", s_3e)'
)
a4_r2_path = OUT / "audit4_r2_deep_solvers.py"
a4_r2_path.write_text(a4_r2)
r4 = subprocess.run(["/Users/computer/checkmate-work/.venv/bin/python", str(a4_r2_path)], env=env4, capture_output=True, text=True)
(OUT / "audit4_r2.log").write_text(r4.stdout + ("\n--- STDERR ---\n" + r4.stderr if r4.stderr else ""))
assert r4.returncode == 0, f"audit4_r2 FAILED:\n{r4.stdout}\n{r4.stderr}"

for line in r4.stdout.splitlines():
    if line.startswith("SA63_AUDIT_") or "SA63_WARN:" in line:
        print(" ", line)

# Hard assertions on ZERO warnings and ZERO bad domain/raw/castling/p31 counters!
assert "SA63_WARN:" not in r4.stdout, "WARNINGS DETECTED IN REV-2 INSTRUMENTED RUN!"
assert "SA63_AUDIT_B2: w4_q=3069 w4_bad_dom=0 w4_bad_raw=0 p31_q=973 p31_bad_fam=0 p31_bad_frame=0 p31_occ_org_ge40=0" in r4.stdout
assert "SA63_AUDIT_3B: castling=0 w4_q=314600 w4_bad_dom=0 w4_bad_raw=0 w4_MISSED_VLEFT=0 p31_q=30800 p31_bad_fam=0 p31_bad_frame=0 p31_occ_org_ge40=0" in r4.stdout
assert "SA63_AUDIT_3C: castling=0 w4_q=80180 w4_bad_dom=0 w4_bad_raw=0 p31_q=535 p31_bad_fam=0 p31_bad_frame=0 p31_occ_org_ge40=0" in r4.stdout
assert "SA63_AUDIT_3E: castling=0 w4_q=71880 w4_bad_dom=0 w4_bad_raw=0 p31_q=43578 p31_bad_fam=0 p31_bad_frame=0 p31_occ_org_ge40=0" in r4.stdout

print("\n" + "=" * 80)
print("ALL 6 ROUND-2 VERIFICATION CHECKS PASSED WITH ZERO DEFECTS!")
print("=" * 80)
