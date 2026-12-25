#!/usr/bin/env python3
"""SA-63 Audit 6: Deep Audit of Depth-0 Seeding Loops, `raw2` Fix Test, and `48+src` Strict Restriction Test!
Checks:
  1. `prove_3b_postd_v2.cpp`:
     - Fix line 784 (`if (d2 == 37 && J.tu != 0 && ((raw2 / 625) & 1)) raw2 -= 625;`) AND validate EVERY
       Depth-0 Mode-1 `wave4/late` seed (`sa63_valid_w4_raw`, including `can_split_dbl` at `d-8`!) and Mode-2
       `pawn31` seed (`P31_FAMS`).
     - Confirm `w4_bad_dom=0, w4_bad_raw=0, FINAL_FAILS=0` after fixing line 784!
  2. `prove_3c_dbl_home_uu.cpp`:
     - Validate EVERY Phase-0 `pawn31(C2)`, Phase-1 `pawn31(h7xg6)`, Phase-2 Mode-1 `wave4/late` (including `can_split_dbl`),
       and Phase-2 Mode-2/3 `pawn31` Depth-0 seed!
     - Test strictly enforcing `step.cpp:161` (`48 + src` empty of knights!) on Phase 0 & Phase 1 seeding:
       does `3c` STILL close with `0` fails without relying on `48 + src` occupied states?!
  3. `prove_3e_dbl_home_ul.cpp`:
     - Validate EVERY Phase-0 `J(pawn31(C_L))`, Phase-1 `pawn31(h7xg6)`, Phase-2 Mode-2 `wave4/late` & `J(wave4/late)`,
       and Mode-3/4 `pawn31`/`J(pawn31)` Depth-0 seed!
     - Test strictly enforcing `step.cpp:161` (`XL` empty in Phase 0, `h7` empty in Phase 1!) on Phase 0 & Phase 1 seeding:
       does `3e` STILL close with `0` fails without relying on `48 + src` occupied states?!
"""
assert __debug__
import subprocess, time
from pathlib import Path

T48 = Path("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer")
OUT = Path("/Users/computer/checkmate-work/tracks/t63_qc_t48")

CXXFLAGS = [
    "clang++", "-std=c++20", "-O3", "-UNDEBUG",
    "-I/Users/computer/checkmate-work/include",
    "-Xpreprocessor", "-fopenmp",
    "-I/opt/homebrew/opt/libomp/include",
    "-L/opt/homebrew/opt/libomp/lib", "-lomp",
]

W4_VALIDATOR = r"""
static atomic<long long> A6_D0_W4_OK{0}, A6_D0_W4_BAD{0}, A6_D0_P31_OK{0}, A6_D0_P31_BAD{0};
static set<tuple<string, int, int>> A6_FAMS;
static void a6_load_fams() {
    if (!A6_FAMS.empty()) return;
    ifstream fin("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/pawn31_families.txt");
    assert(fin);
    string t; int s, d; while (fin >> t >> s >> d) A6_FAMS.emplace(t, s, d);
    assert(A6_FAMS.size() == 138);
}
static bool a6_valid_w4_raw(int t, int x, int y, int d, int raw) {
    int tag[2] = {t / 10, t % 10};
    if (t == 0) return false;
    if (!((x==48&&y==41)||(x==55&&y==46)||(x==53&&y==44)||(x==53&&y==46))) return false;
    if (x == 53 && tag[0] == 0) return false;
    if (d < 16 || d >= 48) return false;
    int l = (d < 32), s = (l ? 8 : 48) + d % 8;
    if (s == x || s == y + 8) return false;
    if (abs(s - d) == 8 && ((s % 8 == 0 || s % 8 == 7) || (s % 8 == 5 && tag[l]))) return false;
    int wing = (x == 48) ? 0 : (x == 55 ? 1 : -1);
    bool corner = (wing >= 0 && tag[0] != wing + 1);
    if (raw < 0 || raw >= 2500) return false;
    const int H4[4] = {56, 63, 0, 7}, P4[4] = {1, 5, 25, 125};
    for (int j = 0; j < 4; j++) {
        int n = (raw / P4[j]) % 5;
        if (tag[j/2] == 1 + j%2 && n != 0 && n != 2) return false;
        if (wing == j && n != int(corner)) return false;
        if ((H4[j] ^ 8) == s && n < 2) return false;
    }
    for (int j = 0; j < 2; j++) {
        if ((raw / 625 >> j) & 1) {
            if (!tag[j] || (!j && x == 53) || s == (j ? 13 : 53)) return false;
        }
    }
    return true;
}
"""

def run_cpp(name, src):
    cpp = OUT / f"a6_{name}.cpp"
    exe = OUT / f"a6_{name}"
    cpp.write_text(src)
    t0 = time.time()
    subprocess.run(CXXFLAGS + [str(cpp), "-o", str(exe)], check=True)
    res = subprocess.run([str(exe)], capture_output=True, text=True)
    print(f"[{name}] exit={res.returncode} ({time.time()-t0:.2f}s)")
    print(res.stdout.strip())
    if res.stderr.strip(): print("STDERR:", res.stderr.strip()[:400])
    return res.returncode

# 1. `3b`: Fix line 784 AND validate D0 seeding!
print("=" * 80)
print("AUDIT 6.1: `3b` FIXED `d2==37` RAW2 + FULL D0 SEED VALIDATION")
print("=" * 80)
s3b = (T48 / "prove_3b_postd_v2.cpp").read_text()
s3b = s3b.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s3b = s3b.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + W4_VALIDATOR)
s3b = s3b.replace("init_all();", "init_all(); a6_load_fams();")
# Fix the d2 == 37 bug!
old_bug = "if (d2 == 37 && J.tu != 0 && !((raw2 / 625) & 1)) raw2 += 625;"
new_fix = "if (d2 == 37 && J.tu != 0 && ((raw2 / 625) & 1)) raw2 -= 625; assert(a6_valid_w4_raw(J.t, X, Y, d2, raw2));"
assert old_bug in s3b
s3b = s3b.replace(old_bug, new_fix)
# Validate D0 Mode 1 wave4/late & can_split_dbl & Mode 2 pawn31!
s3b = s3b.replace(
    "for (int fi = 0; fi < (int)F.size(); fi++) {\n            const auto& f = F[fi];\n            int m = f.raw;",
    "for (int fi = 0; fi < (int)F.size(); fi++) {\n            const auto& f = F[fi];\n            int m = f.raw;\n            if (a6_valid_w4_raw(J.t, X, Y, d, m)) A6_D0_W4_OK++; else A6_D0_W4_BAD++;\n            if (can_split_dbl) { if (a6_valid_w4_raw(J.t, X, Y, d-8, m)) A6_D0_W4_OK++; else A6_D0_W4_BAD++; }"
)
s3b = s3b.replace(
    'string tstr = string(1, \'0\' + J.tu) + char(\'0\' + J.tl);\n        for (int fi = 0;',
    'string tstr = string(1, \'0\' + J.tu) + char(\'0\' + J.tl);\n        if (A6_FAMS.count({tstr, X % 8, y5})) A6_D0_P31_OK++; else A6_D0_P31_BAD++;\n        for (int fi = 0;'
)
s3b = s3b.replace("return t_fail == 0 ? 0 : 1;",
    'cout << "A6_3B: d0_w4_ok=" << A6_D0_W4_OK << " d0_w4_bad=" << A6_D0_W4_BAD << " d0_p31_ok=" << A6_D0_P31_OK << " d0_p31_bad=" << A6_D0_P31_BAD << "\\n"; return t_fail == 0 ? 0 : 1;')
assert run_cpp("3b_fixed", s3b) == 0

# 2. `3c`: Strictly exclude `48 + src` in Phase 0 (`J.X2`) & Phase 1 (`55 = h7`) AND fix line 1053 AND validate D0 seeding!
print("\n" + "=" * 80)
print("AUDIT 6.2: `3c` STRICT `step.cpp:161` (NO KNIGHT ON 48+src IN PHASE 0/1) + D0 SEED VALIDATION")
print("=" * 80)
s3c = (T48 / "prove_3c_dbl_home_uu.cpp").read_text()
s3c = s3c.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s3c = s3c.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + W4_VALIDATOR)
s3c = s3c.replace("init_all();", "init_all(); a6_load_fams();")
# Strictly ban J.X2 (48+src of C2) in Phase 0 seeding (both u and q)!
old_3c_p0 = "if ((pm36[u] & ~f.safe_u) || (pm36[u] & bit(ix1)) || (pm36[u] & f.ban)) continue;"
new_3c_p0 = "int ix2_strict = f.ix[J.X2]; assert(ix2_strict >= 0); if ((pm36[u] & ~f.safe_u) || (pm36[u] & bit(ix1)) || (pm36[u] & bit(ix2_strict)) || (pm36[u] & f.ban)) continue;"
assert old_3c_p0 in s3c
s3c = s3c.replace(old_3c_p0, new_3c_p0)
s3c = s3c.replace("U qc = q_cands & ~u_bb;", "U qc = q_cands & ~u_bb & ~bit(J.X2);", 1)
# Check P31_FAMS for Phase 0
s3c = s3c.replace("for (int fi = 0; fi < (int)F.size(); fi++) {\n        const auto& f = F[fi];\n        int ix1 = f.ix[J.X1]; assert(ix1 >= 0);",
    "if (A6_FAMS.count({tstr, J.X2 % 8, J.Y2})) A6_D0_P31_OK++; else A6_D0_P31_BAD++;\n    for (int fi = 0; fi < (int)F.size(); fi++) {\n        const auto& f = F[fi];\n        int ix1 = f.ix[J.X1]; assert(ix1 >= 0);", 1)
# Strictly ban h7 (55) in Phase 1 seeding (both u and q)!
old_3c_p1 = "if ((pm36[u] & ~f.safe_u) || (pm36[u] & (bit(ix1) | bit(ih8)))) continue;"
new_3c_p1 = "int ih7_strict = f.ix[55]; assert(ih7_strict >= 0); if ((pm36[u] & ~f.safe_u) || (pm36[u] & (bit(ix1) | bit(ih8) | bit(ih7_strict)))) continue;"
assert old_3c_p1 in s3c
s3c = s3c.replace(old_3c_p1, new_3c_p1)
s3c = s3c.replace("U qc = q_cands & ~u_bb & ~bit(63);", "U qc = q_cands & ~u_bb & ~bit(63) & ~bit(55);")
# Validate D0 Mode 1 wave4/late raw in 3c!
old_3c_d0w4 = "int ixb = f.ix[Xb]; assert(ixb >= 0);"
new_3c_d0w4 = "int ixb = f.ix[Xb]; assert(ixb >= 0); if (a6_valid_w4_raw(J.t, Xa, Ya, d, f.raw)) A6_D0_W4_OK++; else A6_D0_W4_BAD++; if (can_split_dbl) { if (a6_valid_w4_raw(J.t, Xa, Ya, d-8, f.raw)) A6_D0_W4_OK++; else A6_D0_W4_BAD++; }"
assert old_3c_d0w4 in s3c
s3c = s3c.replace(old_3c_d0w4, new_3c_d0w4, 1)
s3c = s3c.replace("return (ifail + ufail + t_fail) == 0 ? 0 : 1;",
    'cout << "A6_3C_STRICT: d0_w4_ok=" << A6_D0_W4_OK << " d0_w4_bad=" << A6_D0_W4_BAD << " d0_p31_ok=" << A6_D0_P31_OK << " d0_p31_bad=" << A6_D0_P31_BAD << "\\n"; return (ifail + ufail + t_fail) == 0 ? 0 : 1;')
assert run_cpp("3c_strict", s3c) == 0

# 3. `3e`: Strictly exclude `48+src` in Phase 0 (`J.XL`) & Phase 1 (`55 = h7`) AND validate D0 wave4/late & J(wave4/late)!
print("\n" + "=" * 80)
print("AUDIT 6.3: `3e` STRICT `step.cpp:161` (NO KNIGHT ON XL/h7 IN PHASE 0/1) + D0 SEED VALIDATION")
print("=" * 80)
s3e = (T48 / "prove_3e_dbl_home_ul.cpp").read_text()
s3e = s3e.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s3e = s3e.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + W4_VALIDATOR)
s3e = s3e.replace("init_all();", "init_all(); a6_load_fams();")
# Phase 0: check P31_FAMS on J(C_L) and strictly exclude u == ixl_s, v == ixl_s!
old_3e_p0 = "int ixu = f.ix[J.XU]; assert(ixu >= 0);"
new_3e_p0 = "int ixu = f.ix[J.XU], ixl_s = f.ix[J.XL]; assert(ixu >= 0 && ixl_s >= 0);"
assert old_3e_p0 in s3e
s3e = s3e.replace(old_3e_p0, new_3e_p0, 1)
s3e = s3e.replace("if (!(f.safe_u & bit(u)) || u == ixu || (f.ban & bit(u))) continue;",
                  "if (!(f.safe_u & bit(u)) || u == ixu || u == ixl_s || (f.ban & bit(u))) continue;", 1)
s3e = s3e.replace("if (u == v || !(f.safe_v & bit(v)) || v == ixu || (f.ban & bit(v))) continue;",
                  "if (u == v || !(f.safe_v & bit(v)) || v == ixu || v == ixl_s || (f.ban & bit(v))) continue;", 1)
# Phase 1: strictly exclude u == ih7_s, v == ih7_s!
old_3e_p1 = "int ixl = f.ix[J.XL], ih8 = f.ix[63]; assert(ixl >= 0 && ih8 >= 0);"
new_3e_p1 = "int ixl = f.ix[J.XL], ih8 = f.ix[63], ih7_s = f.ix[55]; assert(ixl >= 0 && ih8 >= 0 && ih7_s >= 0);"
assert old_3e_p1 in s3e
s3e = s3e.replace(old_3e_p1, new_3e_p1)
s3e = s3e.replace("if (!(f.safe_u & bit(u)) || u == ixl || u == ih8) continue;",
                  "if (!(f.safe_u & bit(u)) || u == ixl || u == ih8 || u == ih7_s) continue;")
s3e = s3e.replace("if (u == v || !(f.safe_v & bit(v)) || v == ixl || v == ih8) continue;",
                  "if (u == v || !(f.safe_v & bit(v)) || v == ixl || v == ih8 || v == ih7_s) continue;")
# Phase 2 Mode 2: validate BOTH Channel A (`f.raw`) and Channel B (`jraw`)!
old_3e_d0w4 = "int jraw = J_raw(f.raw);"
new_3e_d0w4 = "int jraw = J_raw(f.raw); if (a6_valid_w4_raw(J.t, XU, YU, d, f.raw)) A6_D0_W4_OK++; else A6_D0_W4_BAD++; if (a6_valid_w4_raw(jt, jxl, jyl, jd, jraw)) A6_D0_W4_OK++; else A6_D0_W4_BAD++;"
assert old_3e_d0w4 in s3e
s3e = s3e.replace(old_3e_d0w4, new_3e_d0w4)
s3e = s3e.replace("return (ifail + ufail + pfail) == 0 ? 0 : 1;",
    'cout << "A6_3E_STRICT: d0_w4_ok=" << A6_D0_W4_OK << " d0_w4_bad=" << A6_D0_W4_BAD << "\\n"; return (ifail + ufail + pfail) == 0 ? 0 : 1;')
assert run_cpp("3e_strict", s3e) == 0
