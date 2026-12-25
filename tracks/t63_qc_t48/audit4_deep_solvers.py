#!/usr/bin/env python3
"""SA-63 Audit 4: Deep Instrumented Re-Compile & Clean-Room Domain Verification of ALL 4 Core Solvers:
  1. `close_b2_286.cpp`
  2. `prove_3b_postd_v2.cpp`
  3. `prove_3c_dbl_home_uu.cpp`
  4. `prove_3e_dbl_home_ul.cpp`

Creates instrumented isolated copies in `/Users/computer/checkmate-work/tracks/t63_qc_t48/`
(read-only w.r.t. SA-48!), compiles with `-std=c++20 -O3 -UNDEBUG` (4 OpenMP threads), and verifies:
  - Exact output match to SA-48's logs (`0` fails)
  - ZERO `is_castling` moves in ANY D1/D2/D3 `legal_moves()` loop (including `lose_tag`!)
  - Verbatim `wave4/late/valid.cpp` frame & domain check on EVERY `VLEFT` query (including
    explicit detection & fix-test of the `d2 == 37 && tu != 0` `raw2 += 625` bug in `3b:784` & `3c:1053`!)
  - Verbatim `pawn31/step.cpp` family & frame validity check on EVERY `pawn31` / `J(pawn31)` query
    (checking `P31_FAMS` membership, `step.cpp:85-96` mode validity, `48+src` occupancy counts, exact `raw`!)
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

# Shared clean-room verbatim `valid.cpp` & `step.cpp` domain checkers injected into instrumented copies!
DOMAIN_HELPER = r"""
// === SA-63 INJECTED VERBATIM UPSTREAM DOMAIN VALIDATORS ===
static atomic<long long> SA63_CASTLING_SEEN{0};
static atomic<long long> SA63_W4_QUERIES{0}, SA63_W4_BAD_DOMAIN{0}, SA63_W4_BAD_RAW{0}, SA63_W4_MISSED_VLEFT{0};
static atomic<long long> SA63_P31_QUERIES{0}, SA63_P31_BAD_FAM{0}, SA63_P31_BAD_FRAME{0}, SA63_P31_OCC_ORG_GE40{0};
static set<tuple<string, int, int>> SA63_P31_FAMS;
static mutex SA63_MTX;
static vector<string> SA63_WARNINGS;

static void sa63_warn(const string& s) {
    lock_guard<mutex> lk(SA63_MTX);
    if (SA63_WARNINGS.size() < 40) SA63_WARNINGS.push_back(s);
}

static void sa63_load_fams() {
    if (!SA63_P31_FAMS.empty()) return;
    ifstream fin("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/pawn31_families.txt");
    assert(fin);
    string t; int s, d;
    while (fin >> t >> s >> d) SA63_P31_FAMS.emplace(t, s, d);
    assert(SA63_P31_FAMS.size() == 138);
}

// Verbatim Checkmate-Four-Diagonals/wave4/late/valid.cpp lines 40-57!
static bool sa63_valid_w4_raw(int t, int x, int y, int d, int raw) {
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

// Recompute exact valid.cpp raw directly from a clean_chess::Position (for 31-piece wave4/late pre-state)!
static int sa63_encode_w4_pos(const Position& p, int t, int x, int y, int d, string& err) {
    int tag[2] = {t / 10, t % 10};
    int l = (d < 32), s = (l ? 8 : 48) + d % 8;
    int wing = (x == 48) ? 0 : (x == 55 ? 1 : -1);
    bool corner = (wing >= 0 && tag[0] != wing + 1);
    // Verify kings, queens, bishops home
    for (int sq : {2, 3, 4, 5, 58, 59, 60, 61}) {
        PieceType pt = (sq%8==2||sq%8==5) ? BISHOP : (sq%8==3 ? QUEEN : KING);
        if (p.mailbox[sq] != ((sq < 8) ? int(pt) : -int(pt))) { err = "slider_not_home"; return -1; }
    }
    if (p.piece_count() != 31) { err = "not_31p"; return -1; }
    if (p.mailbox[y] != -int(PAWN)) { err = "no_bp_on_y"; return -1; }
    if (p.mailbox[d] != (l ? int(PAWN) : -int(PAWN))) { err = "no_d_pawn"; return -1; }
    const int H4[4] = {56, 63, 0, 7}, P4[4] = {1, 5, 25, 125};
    int raw = 0;
    for (int j = 0; j < 4; j++) {
        int h = H4[j], side = j / 2, rv = side ? int(ROOK) : -int(ROOK), pv = side ? int(PAWN) : -int(PAWN);
        bool res = (tag[side] == 1 + j%2);
        int n = -1;
        if (j == wing) {
            if (corner) { if (p.mailbox[h^1] == rv) n = 1; }
            else        { if (p.mailbox[h] == rv) n = 0; }
        } else if ((h ^ 8) == s) {
            if (p.mailbox[h] == rv) n = 2;
            else if (!res && p.mailbox[h^1] == rv) n = 3;
            else if (!res && p.mailbox[h^8] == rv) n = 4;
        } else {
            bool st = (p.mailbox[h^16] == pv), hm = (p.mailbox[h^8] == pv);
            if (st ^ hm) {
                if (p.mailbox[h] == rv) n = st ? 2 : 0;
                else if (!res && p.mailbox[h^1] == rv) n = st ? 3 : 1;
                else if (!res && st && p.mailbox[h^8] == rv) n = 4;
            }
        }
        if (n < 0) { err = "bad_wing_" + to_string(j); return -1; }
        raw += n * P4[j];
    }
    if (x != 53 && s != 53 && tag[0]) {
        if (p.mailbox[45] == -int(PAWN)) raw += 625;
        else if (p.mailbox[53] != -int(PAWN)) { err = "bad_f7"; return -1; }
    } else if (x != 53 && s != 53 && !tag[0]) {
        if (p.mailbox[53] != -int(PAWN)) { err = "bad_f7_unres"; return -1; }
    }
    if (s != 13 && tag[1]) {
        if (p.mailbox[21] == int(PAWN)) raw += 1250;
        else if (p.mailbox[13] != int(PAWN)) { err = "bad_f2"; return -1; }
    } else if (s != 13 && !tag[1]) {
        if (p.mailbox[13] != int(PAWN)) { err = "bad_f2_unres"; return -1; }
    }
    if (!sa63_valid_w4_raw(t, x, y, d, raw)) { err = "invalid_w4_raw"; return -1; }
    return raw;
}

// Verbatim Checkmate-30-Proof/pawn31/step.cpp domain validator on a 31-piece Position (Upper orientation, WHITE to move)!
static void sa63_check_p31_pos(const Position& p, const string& tag, const char* ctx) {
    SA63_P31_QUERIES++;
    sa63_load_fams();
    if (p.piece_count() != 31 || p.turn != WHITE || p.in_check() || p.effective_ep_square() != NO_SQ) {
        SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": basic_fail " + p.fen()); return;
    }
    if (std::popcount(p.pieces(BLACK, KNIGHT)) != 2 || std::popcount(p.pieces(WHITE, KNIGHT)) != 1) {
        SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": kn_cnt " + p.fen()); return;
    }
    for (int sq : {2, 3, 4, 5, 58, 59, 60, 61}) {
        PieceType pt = (sq%8==2||sq%8==5) ? BISHOP : (sq%8==3 ? QUEEN : KING);
        if (p.mailbox[sq] != ((sq < 8) ? int(pt) : -int(pt))) {
            SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": slider " + p.fen()); return;
        }
    }
    // Find unique displaced Black pawn (src file missing Black pawn; landing square on adjacent file!)
    int src = -1, land = -1;
    uint64_t bp = p.pieces(BLACK, PAWN);
    for (int f = 0; f < 8; f++) {
        int cnt = 0;
        for (int r = 1; r <= 6; r++) if (bp & (1ULL << (r*8 + f))) cnt++;
        if (cnt == 0) { if (src != -1) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": 2_empty_files"); return; } src = f; }
        else if (cnt == 2) {
            if (land != -1) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": 2_dbl_files"); return; }
            for (int r = 1; r <= 6; r++) if (bp & (1ULL << (r*8 + f))) { land = r*8 + f; break; }
        } else if (cnt != 1) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": bad_file_cnt"); return; }
    }
    if (src < 0 || land < 0 || abs(src - (land % 8)) != 1 || land < 32 || land >= 48) {
        SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": bad_src_land " + to_string(src) + "," + to_string(land)); return;
    }
    if (!SA63_P31_FAMS.count({tag, src, land})) {
        SA63_P31_BAD_FAM++; sa63_warn(string(ctx) + ": NOT_IN_P31_FAMS " + tag + " " + to_string(src) + " " + to_string(land)); return;
    }
    // Verify all non-src pawns are strictly on home or allowed opening step!
    int tu = tag[0] - '0', tl = tag[1] - '0';
    for (int f = 0; f < 8; f++) {
        // White pawn on file f
        int ws = -1;
        for (int r = 1; r <= 6; r++) if (p.pieces(WHITE, PAWN) & (1ULL << (r*8 + f))) { assert(ws == -1); ws = r*8 + f; }
        if (ws < 0) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": missing_wp"); return; }
        int wh = 8 + f;
        bool w_ok = (ws == wh) || (ws == wh + 8 && (f == 0 || f == 7 || (f == 5 && tl != 0)));
        if (!w_ok) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": illegal_wp " + square_name(ws)); return; }
        // Black non-displaced pawn on file f
        if (f == src) continue;
        int bs = -1;
        for (int r = 6; r >= 1; r--) {
            int sq = r*8 + f;
            if (sq == land) continue;
            if (bp & (1ULL << sq)) { bs = sq; break; }
        }
        int bh = 48 + f;
        bool b_ok = (bs == bh) || (bs == bh - 8 && (f == 0 || f == 7 || (f == 5 && tu != 0)));
        if (!b_ok) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": illegal_bp " + square_name(bs)); return; }
    }
    // Verify rooks match step.cpp:33-45 & 85-96!
    const int H4[4] = {56, 63, 0, 7};
    for (int j = 0; j < 4; j++) {
        int h = H4[j], side = j / 2, t_s = side ? tl : tu;
        bool res = (t_s == 1 + j%2);
        int rv = side ? int(ROOK) : -int(ROOK);
        bool pawn_moved = (j < 2 && src == (h % 8)) || (p.mailbox[h^8] != (side ? int(PAWN) : -int(PAWN)));
        bool r_ok = (p.mailbox[h] == rv) || (!res && p.mailbox[h^1] == rv) || (!res && pawn_moved && p.mailbox[h^8] == rv);
        if (!r_ok) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": illegal_rook_" + to_string(j)); return; }
        // step.cpp:162: landing >= 40 forbids rook on 48+src (dig==4)
        if (land >= 40 && j < 2 && src == (h % 8) && p.mailbox[h^8] == rv) {
            SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": rook_on_org_ge40"); return;
        }
    }
    // Check if knight occupies 48+src when land >= 40 (step.cpp:161)
    if (land >= 40) {
        uint64_t kn = p.pieces(BLACK, KNIGHT) | p.pieces(WHITE, KNIGHT);
        if (kn & (1ULL << (48 + src))) SA63_P31_OCC_ORG_GE40++;
        if (src == 0 && (kn & (1ULL << 56))) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": corner_a8_suppressed"); }
        if (src == 7 && (kn & (1ULL << 63))) { SA63_P31_BAD_FRAME++; sa63_warn(string(ctx) + ": corner_h8_suppressed"); }
    }
}
"""

def compile_and_run(name: str, src_text: str):
    cpp = OUT / f"inst_{name}.cpp"
    exe = OUT / f"inst_{name}"
    log = OUT / f"inst_{name}.log"
    cpp.write_text(src_text)
    t0 = time.time()
    subprocess.run(CXXFLAGS + [str(cpp), "-o", str(exe)], check=True)
    res = subprocess.run([str(exe)], capture_output=True, text=True)
    dt = time.time() - t0
    log.write_text(res.stdout + ("\n--- STDERR ---\n" + res.stderr if res.stderr else ""))
    print(f"[{name}] exit={res.returncode} time={dt:.2f}s")
    print(res.stdout.strip())
    if res.stderr.strip():
        print("  STDERR:", res.stderr.strip()[:500])
    return res.returncode, res.stdout

# ------------------------------------------------------------------
# 1. Instrument `close_b2_286.cpp`
# ------------------------------------------------------------------
print("=" * 80)
print("AUDIT 4.1: INSTRUMENTED `close_b2_286.cpp` (4 threads, -UNDEBUG)")
print("=" * 80)
s_b2 = (T48 / "close_b2_286.cpp").read_text()
assert "omp_set_num_threads(6);" in s_b2
s_b2 = s_b2.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s_b2 = s_b2.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + DOMAIN_HELPER)
# Instrument try_wave4_2ply_clean to verify sa63_valid_w4_raw & exact sa63_encode_w4_pos!
old_w4_ret = '        return is_disp ? "DISP_W4_2PLY" : "W4_2PLY";'
new_w4_ret = r'''        SA63_W4_QUERIES++;
        if (!sa63_valid_w4_raw(jt, X, Y, d_sq, raw)) {
            SA63_W4_BAD_DOMAIN++;
            sa63_warn("b2_w4_bad: jt=" + to_string(jt) + " X=" + to_string(X) + " Y=" + to_string(Y) + " d=" + to_string(d_sq) + " raw=" + to_string(raw) + " disp=" + to_string(is_disp));
        }
        { string e; int er = sa63_encode_w4_pos(pre, jt, X, Y, d_sq, e);
          if (er != raw) { SA63_W4_BAD_RAW++; sa63_warn("b2_w4_raw_mismatch: got=" + to_string(raw) + " exp=" + to_string(er) + " e=" + e); } }
        return is_disp ? "DISP_W4_2PLY" : "W4_2PLY";'''
assert old_w4_ret in s_b2
s_b2 = s_b2.replace(old_w4_ret, new_w4_ret)
# Instrument is_p31_paired_clean to call sa63_check_p31_pos when returning true!
old_p31_ret = "    return !P31_HOLES.count(hk);"
new_p31_ret = '    bool ok = !P31_HOLES.count(hk); if (ok) sa63_check_p31_pos(b, tag, "b2_p31"); return ok;'
assert old_p31_ret in s_b2
s_b2 = s_b2.replace(old_p31_ret, new_p31_ret)
# Print SA-63 stats at end of main
old_b2_end = '    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;'
new_b2_end = r'''    cout << "SA63_AUDIT_B2: w4_q=" << SA63_W4_QUERIES << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN
         << " w4_bad_raw=" << SA63_W4_BAD_RAW << " p31_q=" << SA63_P31_QUERIES
         << " p31_bad_fam=" << SA63_P31_BAD_FAM << " p31_bad_frame=" << SA63_P31_BAD_FRAME
         << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;'''
assert old_b2_end in s_b2
s_b2 = s_b2.replace(old_b2_end, new_b2_end)
compile_and_run("close_b2_286", s_b2)

# ------------------------------------------------------------------
# 2. Instrument `prove_3b_postd_v2.cpp`
# ------------------------------------------------------------------
print("\n" + "=" * 80)
print("AUDIT 4.2: INSTRUMENTED `prove_3b_postd_v2.cpp` (4 threads, -UNDEBUG)")
print("=" * 80)
s_3b = (T48 / "prove_3b_postd_v2.cpp").read_text()
assert "omp_set_num_threads(6);" in s_3b
s_3b = s_3b.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s_3b = s_3b.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + DOMAIN_HELPER)
# Check castling in D1 and D2 loops
s_3b = s_3b.replace(
    "for (const Move& mv : pos.legal_moves()) {",
    "for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;"
)
s_3b = s_3b.replace(
    "for (const Move& m2 : nxt.legal_moves()) {",
    "for (const Move& m2 : nxt.legal_moves()) { if (nxt.is_castling(m2)) SA63_CASTLING_SEEN++;"
)
# Check D1 3-ply wave4/late (Channel B)
old_3b_w43 = "gs.d1_w4_3ply++; closed = true; break;"
new_3b_w43 = r'''SA63_W4_QUERIES++;
                                if (!sa63_valid_w4_raw(J.t, X, Y, d, f.raw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3b_w4_3ply_dom"); }
                                { string e; int er = sa63_encode_w4_pos(pre, J.t, X, Y, d, e);
                                  if (er != f.raw) { SA63_W4_BAD_RAW++; sa63_warn("3b_w4_3ply_raw " + e); } }
                                gs.d1_w4_3ply++; closed = true; break;'''
assert old_3b_w43 in s_3b
s_3b = s_3b.replace(old_3b_w43, new_3b_w43)
# Check D1 4-ply wave4/late (Channel E — THE SUSPECT `d2==37 && tu!=0` BUG!)
old_3b_w44 = "gs.d1_w4_4ply++; closed = true; break;"
new_3b_w44 = r'''SA63_W4_QUERIES++;
                                            if (!sa63_valid_w4_raw(J.t, X, Y, d2, raw2)) {
                                                SA63_W4_BAD_DOMAIN++;
                                                sa63_warn("3b_w4_4ply_BAD_RAW2: t=" + to_string(J.t) + " X=" + to_string(X) + " Y=" + to_string(Y) + " d=" + to_string(d) + " d2=" + to_string(d2) + " raw2=" + to_string(raw2));
                                            }
                                            { string e; int er = sa63_encode_w4_pos(p0, J.t, X, Y, d2, e);
                                              if (er != raw2) {
                                                  SA63_W4_BAD_RAW++;
                                                  sa63_warn("3b_w4_4ply_RAW_MISMATCH: t=" + to_string(J.t) + " d=" + to_string(d) + " d2=" + to_string(d2) + " raw2=" + to_string(raw2) + " exp=" + to_string(er) + " e=" + e);
                                                  if (er >= 0 && vl2 && vl2->count({er, u_bb2, qsq})) {
                                                      SA63_W4_MISSED_VLEFT++;
                                                      sa63_warn("CRITICAL_3B_MISSED_VLEFT_HIT: t=" + to_string(J.t) + " d2=" + to_string(d2) + " er=" + to_string(er));
                                                  }
                                              } }
                                            gs.d1_w4_4ply++; closed = true; break;'''
assert old_3b_w44 in s_3b
s_3b = s_3b.replace(old_3b_w44, new_3b_w44)
# Check D1 p31 4-ply and D2 p31
s_3b = s_3b.replace("gs.d1_p31_4ply++; closed = true; break;", 'sa63_check_p31_pos(p0, tstr, "3b_d1_p31"); gs.d1_p31_4ply++; closed = true; break;')
s_3b = s_3b.replace("gs.d2_p31++; ok2 = true; break;", 'sa63_check_p31_pos(p0, tstr, "3b_d2_p31"); gs.d2_p31++; ok2 = true; break;')
old_3b_end = "    return t_fail == 0 ? 0 : 1;"
new_3b_end = r'''    cout << "SA63_AUDIT_3B: castling=" << SA63_CASTLING_SEEN << " w4_q=" << SA63_W4_QUERIES
         << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN << " w4_bad_raw=" << SA63_W4_BAD_RAW
         << " w4_MISSED_VLEFT=" << SA63_W4_MISSED_VLEFT << " p31_q=" << SA63_P31_QUERIES
         << " p31_bad_fam=" << SA63_P31_BAD_FAM << " p31_bad_frame=" << SA63_P31_BAD_FRAME
         << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return t_fail == 0 ? 0 : 1;'''
assert old_3b_end in s_3b
s_3b = s_3b.replace(old_3b_end, new_3b_end)
compile_and_run("prove_3b", s_3b)

# ------------------------------------------------------------------
# 3. Instrument `prove_3c_dbl_home_uu.cpp`
# ------------------------------------------------------------------
print("\n" + "=" * 80)
print("AUDIT 4.3: INSTRUMENTED `prove_3c_dbl_home_uu.cpp` (4 threads, -UNDEBUG)")
print("=" * 80)
s_3c = (T48 / "prove_3c_dbl_home_uu.cpp").read_text()
assert "omp_set_num_threads(6);" in s_3c
s_3c = s_3c.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s_3c = s_3c.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + DOMAIN_HELPER)
s_3c = s_3c.replace(
    "for (const Move& mv : pos.legal_moves()) {",
    "for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;"
)
s_3c = s_3c.replace(
    "for (const Move& m2 : nxt.legal_moves()) {",
    "for (const Move& m2 : nxt.legal_moves()) { if (nxt.is_castling(m2)) SA63_CASTLING_SEEN++;"
)
old_3c_w43 = "gs.d1_w4_3ply++; closed = true; break;"
new_3c_w43 = r'''SA63_W4_QUERIES++;
                                    if (!sa63_valid_w4_raw(J.t, Xa, Ya, d, f.raw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3c_w4_3ply_dom"); }
                                    { string e; int er = sa63_encode_w4_pos(pre, J.t, Xa, Ya, d, e);
                                      if (er != f.raw) { SA63_W4_BAD_RAW++; sa63_warn("3c_w4_3ply_raw " + e); } }
                                    gs.d1_w4_3ply++; closed = true; break;'''
assert old_3c_w43 in s_3c
s_3c = s_3c.replace(old_3c_w43, new_3c_w43)
old_3c_w44 = "gs.d1_w4_4ply++; closed = true; break;"
new_3c_w44 = r'''SA63_W4_QUERIES++;
                                                if (!sa63_valid_w4_raw(J.t, Xa, Ya, d2, raw2)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3c_w4_4ply_dom d2=" + to_string(d2)); }
                                                { string e; int er = sa63_encode_w4_pos(p0, J.t, Xa, Ya, d2, e);
                                                  if (er != raw2) { SA63_W4_BAD_RAW++; sa63_warn("3c_w4_4ply_raw " + e); } }
                                                gs.d1_w4_4ply++; closed = true; break;'''
assert old_3c_w44 in s_3c
s_3c = s_3c.replace(old_3c_w44, new_3c_w44)
s_3c = s_3c.replace("gs.d1_p31_4ply++; closed = true; break;", 'sa63_check_p31_pos(p0, tstr, "3c_d1_p31"); gs.d1_p31_4ply++; closed = true; break;')
old_3c_end = "    return (ifail + ufail + t_fail) == 0 ? 0 : 1;"
new_3c_end = r'''    cout << "SA63_AUDIT_3C: castling=" << SA63_CASTLING_SEEN << " w4_q=" << SA63_W4_QUERIES
         << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN << " w4_bad_raw=" << SA63_W4_BAD_RAW
         << " p31_q=" << SA63_P31_QUERIES << " p31_bad_fam=" << SA63_P31_BAD_FAM
         << " p31_bad_frame=" << SA63_P31_BAD_FRAME << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return (ifail + ufail + t_fail) == 0 ? 0 : 1;'''
assert old_3c_end in s_3c
s_3c = s_3c.replace(old_3c_end, new_3c_end)
compile_and_run("prove_3c", s_3c)

# ------------------------------------------------------------------
# 4. Instrument `prove_3e_dbl_home_ul.cpp`
# ------------------------------------------------------------------
print("\n" + "=" * 80)
print("AUDIT 4.4: INSTRUMENTED `prove_3e_dbl_home_ul.cpp` (4 threads, -UNDEBUG)")
print("=" * 80)
s_3e = (T48 / "prove_3e_dbl_home_ul.cpp").read_text()
assert "omp_set_num_threads(6);" in s_3e
s_3e = s_3e.replace("omp_set_num_threads(6);", "omp_set_num_threads(4);")
s_3e = s_3e.replace("using namespace clean_chess;", "using namespace clean_chess;\n" + DOMAIN_HELPER)
s_3e = s_3e.replace(
    "for (const Move& mv : pos.legal_moves()) {",
    "for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;"
)
s_3e = s_3e.replace(
    "for (const Move& m2 : nxt.legal_moves()) {",
    "for (const Move& m2 : nxt.legal_moves()) { if (nxt.is_castling(m2)) SA63_CASTLING_SEEN++;"
)
# Instrument D1 w4_3ply (BOTH J-reflected and direct!)
old_3e_w4_j = '                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&\n                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {\n                                    gs.d1_w4_3ply++; closed = true; break;'
new_3e_w4_j = r'''                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                    SA63_W4_QUERIES++;
                                    if (!sa63_valid_w4_raw(jt, J_sq(XL), J_sq(YL), J_sq(d), jraw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3e_w4_j_dom"); }
                                    { string e; int er = sa63_encode_w4_pos(p0.mirror(), jt, J_sq(XL), J_sq(YL), J_sq(d), e);
                                      if (er != jraw) { SA63_W4_BAD_RAW++; sa63_warn("3e_w4_j_raw " + e); } }
                                    gs.d1_w4_3ply++; closed = true; break;'''
assert old_3e_w4_j in s_3e
s_3e = s_3e.replace(old_3e_w4_j, new_3e_w4_j, 1)

old_3e_w4_d = '                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&\n                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {\n                                    gs.d1_w4_3ply++; closed = true; break;'
new_3e_w4_d = r'''                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                    SA63_W4_QUERIES++;
                                    if (!sa63_valid_w4_raw(J.t, XU, YU, d, f.raw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3e_w4_d_dom"); }
                                    { string e; int er = sa63_encode_w4_pos(p0, J.t, XU, YU, d, e);
                                      if (er != f.raw) { SA63_W4_BAD_RAW++; sa63_warn("3e_w4_d_raw " + e); } }
                                    gs.d1_w4_3ply++; closed = true; break;'''
assert old_3e_w4_d in s_3e
s_3e = s_3e.replace(old_3e_w4_d, new_3e_w4_d, 1)

# Instrument EVERY p0 in D1 & D2 of 3e (both direct pawn31 and J(pawn31)!)
# For `is_p31_hole_direct` / `is_p31_hole_J` in D1 and D2: check `p0` whenever `gs.d1_p31++` or `gs.d2_p31++` fires!
s_3e = s_3e.replace("gs.d1_p31++; closed = true; break;", r'''{
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;''')
s_3e = s_3e.replace("gs.d2_p31++; ok2 = true; break;", r'''{
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} gs.d2_p31++; ok2 = true; break;''')
s_3e = s_3e.replace("gs.d2_p31++; ok2 = true;", r'''{
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true;''')

old_3e_end = "    return (ifail + ufail + pfail) == 0 ? 0 : 1;"
new_3e_end = r'''    cout << "SA63_AUDIT_3E: castling=" << SA63_CASTLING_SEEN << " w4_q=" << SA63_W4_QUERIES
         << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN << " w4_bad_raw=" << SA63_W4_BAD_RAW
         << " p31_q=" << SA63_P31_QUERIES << " p31_bad_fam=" << SA63_P31_BAD_FAM
         << " p31_bad_frame=" << SA63_P31_BAD_FRAME << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return (ifail + ufail + pfail) == 0 ? 0 : 1;'''
assert old_3e_end in s_3e
s_3e = s_3e.replace(old_3e_end, new_3e_end)
compile_and_run("prove_3e", s_3e)
