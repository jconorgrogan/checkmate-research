#!/usr/bin/env python3
"""SA-63 Audit 3: Independent Verification of Upstream `pawn31/step.cpp` Domain!
Checks TWO critical questions on an isolated copy of `step.cpp` compiled in `t63_qc_t48/`:
  1. `landing < 40` ("all" mode): Does `step.cpp` with `"all"` (allowing origin `40+src` to be occupied
     on `a6xb5, h6xg5, f6xe5, f6xg5`) REALLY produce ZERO extra misses beyond `filter.log` (`1,075` holes)?
     (Verifies `Checkmate-Four-Diagonals/README.md:60` directly!)
  2. `landing >= 40` (home-rank captures `a7xb6, h7xg6, f7xe6, f7xg6`, etc.):
     Does `step.cpp` have ANY UNLOGGED MISSES (`h[key3(m, 1, u, v)] == 255`) when a knight occupies
     `48 + src` (`X`, the capture origin square), which `step.cpp:161` skipped via `continue;`?!
     CRITICAL because SA-48's `3c` Phase 0/1 and `3e` Phase 0/1 seed from `pawn31` WITHOUT excluding `48 + src`!
"""
assert __debug__
import subprocess
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

P31 = Path("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
           "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
           "Checkmate-30-Proof/pawn31")
OUT = Path("/Users/computer/checkmate-work/tracks/t63_qc_t48")

# 1. Compile untouched step.cpp to OUT/step_orig
src_orig = (P31 / "step.cpp").read_text()
(OUT / "step_orig.cpp").write_text(src_orig)
subprocess.run(["clang++", "-std=c++20", "-O3", "-UNDEBUG",
                "-I/Users/computer/checkmate-work/include",
                str(OUT / "step_orig.cpp"), "-o", str(OUT / "step_orig")], check=True)

# 2. Compile a diagnostic copy `step_check_occ_org.cpp` that checks `h[key3(m,1,u,v)]==255`
#    SPECIFICALLY on states skipped by line 161 (`landing >= 40 && ((o.board(u)|bit(o.slot[v]))&bit(48+src))`)!
target_line = "if(landing>=40&&((o.board(u)|bit(o.slot[v]))&bit(48+src)))continue;"
assert target_line in src_orig
diag_block = """if(landing>=40&&((o.board(u)|bit(o.slot[v]))&bit(48+src))){
 if(h[key3(m,1,u,v)]==255){
   bool corner=(src==0 && ((o.board(u)|bit(o.slot[v]))&bit(56)))||
    (src==7 && ((o.board(u)|bit(o.slot[v]))&bit(63)))||
    (src==5 && landing==46 && bit(o.slot[v])==bit(63));
   if(!corner||src==5){cerr<<"OCC_ORG_MISS "<<argv[2]<<" "<<src<<" "<<landing<<" "<<modes[m]<<" "<<o.board(u)<<" "<<bit(o.slot[v])<<endl;}
 }
 continue;
}"""
src_diag = src_orig.replace(target_line, diag_block)
(OUT / "step_diag.cpp").write_text(src_diag)
subprocess.run(["clang++", "-std=c++20", "-O3", "-UNDEBUG",
                "-I/Users/computer/checkmate-work/include",
                str(OUT / "step_diag.cpp"), "-o", str(OUT / "step_diag")], check=True)

# Load allseeds (189 unique keys)
starts = {}
for line in (P31 / "allseeds").read_text().splitlines():
    key = tuple(line.split()[:7])
    starts.setdefault(key, True)
seed_input = "".join(" ".join(k) + "\n" for k in starts)
families = sorted({k[:3] for k in starts}, key=lambda k: (k[0], int(k[1]), int(k[2])))
assert len(families) == 138

# Check 1: Run `step_orig` with `"all"` on ALL 30 `landing < 40` families and compare stderr vs `full.err`!
print("=" * 80)
print("CHECK 1: `pawn31/step.cpp` WITH `all` ON ALL 30 `landing < 40` FAMILIES")
print("=" * 80)
orig_err_lt40 = sorted(l for l in (P31 / "full.err").read_text().splitlines() if int(l.split()[2]) < 40)
fams_lt40 = [f for f in families if int(f[2]) < 40]
assert len(fams_lt40) == 30

def run_all(fam):
    tag, src, land = fam
    r = subprocess.run([str(OUT / "step_orig"), land, tag, src, "all"],
                       input=seed_input, capture_output=True, text=True, check=True)
    return fam, r.stdout.strip(), r.stderr.splitlines()

with ThreadPoolExecutor(max_workers=4) as ex:
    res_lt40 = list(ex.map(run_all, fams_lt40))

all_err_lt40 = sorted(l for _, _, errs in res_lt40 for l in errs if l.strip())
extra_lt40 = set(all_err_lt40) - set(orig_err_lt40)
print(f"Original full.err (landing < 40): {len(orig_err_lt40)} rows")
print(f"With 'all' mode   (landing < 40): {len(all_err_lt40)} rows")
print(f"EXTRA misses with origin occupied (landing < 40): {len(extra_lt40)}")
if extra_lt40:
    for l in sorted(extra_lt40)[:20]:
        print("  EXTRA_LT40:", l)
else:
    print("CONFIRMED: `step.cpp` with `all` on landing < 40 has ZERO extra misses beyond full.err!")

# Check 2: Run `step_diag` on ALL home-diagonal families in pawn31 (`a7xb6, h7xg6, f7xe6, f7xg6`)!
print("\n" + "=" * 80)
print("CHECK 2: UNLOGGED `OCC_ORG_MISS` (KNIGHT ON `48+src`) IN `pawn31` HOME DIAGONALS (`landing >= 40`)")
print("=" * 80)
home_fams = [f for f in families if (int(f[1]), int(f[2])) in {(0, 41), (7, 46), (5, 44), (5, 46)}]
print(f"Testing {len(home_fams)} home-diagonal pawn31 families: {home_fams}")

def run_diag(fam):
    tag, src, land = fam
    r = subprocess.run([str(OUT / "step_diag"), land, tag, src],
                       input=seed_input, capture_output=True, text=True, check=True)
    occ_misses = [l for l in r.stderr.splitlines() if l.startswith("OCC_ORG_MISS ")]
    return fam, len(occ_misses), occ_misses

with ThreadPoolExecutor(max_workers=4) as ex:
    res_diag = list(ex.map(run_diag, home_fams))

tot_occ_miss = 0
all_occ_lines = []
for fam, cnt, lines in res_diag:
    tot_occ_miss += cnt
    all_occ_lines.extend(lines)
    if cnt > 0:
        print(f"  ALERT! {fam}: {cnt} UNLOGGED OCC_ORG_MISSES (sample: {lines[0]})")
    else:
        print(f"  OK     {fam}: 0 unlogged OCC_ORG_MISSES")
print(f"TOTAL unlogged OCC_ORG_MISSES across all {len(home_fams)} home-diagonal pawn31 families: {tot_occ_miss}")
(OUT / "occ_org_misses.txt").write_text("\n".join(all_occ_lines) + ("\n" if all_occ_lines else ""))
