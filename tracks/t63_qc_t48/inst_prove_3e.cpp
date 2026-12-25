// Track t48 (SA-48): Complete 100.000% Closure of ALL III-preD `3e_dbl_home_UL` Jobs
// (ALL 16 ordered Upper-Lower double-home pairs across ALL 8 nonzero tags -> -10,333,828,125 TDD layouts,
//  driving global 14-pawn ceiling across ALL 30-piece chess to EXACTLY 0!!):
//   C_U in {a7xb6 (48->41), h7xg6 (55->46), f7xe6 (53->44), f7xg6 (53->46)}
//   C_L in {a2xb3 (8->17),  h2xg3 (15->22), f2xe3 (13->20), f2xg3 (13->22)}
//
// Completeness Checklist (Strict Gate 1-4 Discipline):
//   - Phase 0 (Pre-D Immediate-at-C2 Unexcluded Filter):
//     Every ordered `(C_U, C_L, tag)` where Capture #2 (`C_L`, and by J-duality `C_U`) does NOT satisfy
//     its 31-piece home-diagonal exclusion (a2b3 with tl!=1 & no knight on a1; h2g3 with tl!=2 & no knight on h1;
//     f2e3/f2g3 with tl==0) is proved paired IMMEDIATELY at C2 (turn=0) via J(pawn31(C_L)) (excluding J(P31_HOLES))
//     + 2-ply `1. U: C_U, 2. L: N(v_alt->v)` + BFS + clean_chess D1 closer!
//   - Phase 1 (Pre-D Quiet Corner-Unlock Exits `Nh8-f7` [and J-dual `Nh1-f2`]):
//     BOTH escaping knight colors (`u: h8->f7` at turn=1 AND `v: h8->f7` at turn=0!) when C_U==h7g6, tu==1, f7-f6 stepped!
//     Closed directly via `pawn31(h7g6)` (h8 empty, excluding P31_HOLES) + BFS + clean_chess D1 closer!
//   - Phase 2 (ALL 96 surviving simultaneously-excluded `(C_U, C_L, tag)` cases, Mode 1 + Mode 2 + Mode 3):
//     * 1 Upper knight `u` + 1 Lower knight `v` (u != v, 36*36 = 1296 slots per frame).
//     * Trapped corner knights allow EITHER color (`u == corner || v == corner`)!
//     * Mode 1 (`d in 16..47`): direct target-turn 2-ply seeds from BOTH `wave4/late(t, X_U, Y_U, d)` AND
//       `J(wave4/late(J(t), J(X_L), J(Y_L), J(d)))` (excluding ALL 28,216 `*.vleft` & J-reflections)!
//     * Mode 2 (`Y_U -> Y_U-8`, target turn=1): `pawn31(X_U_step x (Y_U-8))` (landing < 40, excluding P31_HOLES)
//       via 1-ply `L: C_L` (-> turn=0) + 2-ply `L: C_L, U: N(u_alt->u)` (-> turn=1)!
//     * Mode 3 (`Y_L -> Y_L+8`, target turn=0): exact J-dual via `J(pawn31)`!
//     * Complete clean_chess.hpp D1 reply closer for any residual D0 misses!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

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


using U = uint64_t;
static inline U bit(int i) { return U(1) << i; }
static inline int pop_lsb(U& x) { int i = std::countr_zero(x); x &= x - 1; return i; }

static constexpr int K1296 = 36 * 36;
static U jump64[64];
static const int HCORN[4] = {56, 63, 0, 7};
static const int P5[4] = {1, 5, 25, 125};
static inline int dig(int m, int j) { return (m / P5[j]) % 5; }

// Exact vertical reflection J (swaps ranks 1<->8, 2<->7, 3<->6, 4<->5; swaps colors)
static inline int J_sq(int sq) { return sq ^ 56; }
static inline U J_bb(U x) {
    U r = 0;
    for (int rk = 0; rk < 8; rk++) r |= ((x >> (8 * rk)) & 0xFFULL) << (8 * (7 - rk));
    return r;
}
static inline int J_raw(int m) {
    int d0 = dig(m, 0), d1 = dig(m, 1), d2 = dig(m, 2), d3 = dig(m, 3);
    int b0 = (m / 625) & 1, b1 = (m / 1250) & 1;
    return d2 + d3 * 5 + d0 * 25 + d1 * 125 + b1 * 625 + b0 * 1250;
}

struct VleftKey {
    int raw; U u_bb; int v_sq;
    bool operator==(const VleftKey& o) const { return raw == o.raw && u_bb == o.u_bb && v_sq == o.v_sq; }
};
struct VleftHash {
    size_t operator()(const VleftKey& k) const {
        uint64_t h = (uint64_t)k.raw * 0x9e3779b97f4a7c15ULL;
        h ^= k.u_bb * 0xbf58476d1ce4e5b9ULL;
        h ^= (uint64_t)k.v_sq * 0x94d049bb133111ebULL;
        return (size_t)(h ^ (h >> 30));
    }
};
static map<array<int, 4>, unordered_set<VleftKey, VleftHash>> VLEFT;

struct HoleKey {
    string tag;
    U wp, bp, wr, br, uk, vk;
    bool operator<(const HoleKey& o) const {
        return tie(tag, wp, bp, wr, br, uk, vk) < tie(o.tag, o.wp, o.bp, o.wr, o.br, o.uk, o.vk);
    }
};
static set<HoleKey> P31_HOLES;

static uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
}

static U compute_w4_ban(int s, int d, int tag_l) {
    bool is_edge_dbl = (abs(s - d) == 16) && (s%8 == 0 || s%8 == 7);
    bool is_resf_dbl = (abs(s - d) == 16) && (s%8 == 5 && tag_l != 0);
    if (is_edge_dbl || is_resf_dbl) return bit((s + d) / 2);
    U res = bit(s);
    if (abs(s - d) == 16) res |= bit((s + d) / 2);
    return res;
}

static void init_all() {
    for (int i = 0; i < 64; i++) {
        assert(J_sq(J_sq(i)) == i);
        jump64[i] = 0;
        for (int j = 0; j < 64; j++)
            if (abs(i/8 - j/8) * abs(i%8 - j%8) == 2) jump64[i] |= bit(j);
    }
    for (int m = 0; m < 2500; m++) assert(J_raw(J_raw(m)) == m);

    const string w4dir = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
                         "Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late/";
    int tot_vl = 0;
    for (const string& ts : {"01", "02", "10", "11", "12", "20", "21", "22"}) {
        ifstream in(w4dir + ts + ".vleft");
        assert(in);
        int t, x, y, d, raw, vsq; U ubb;
        while (in >> t >> x >> y >> d >> raw >> ubb >> vsq) {
            VLEFT[{t, x, y, d}].insert({raw, ubb, vsq});
            tot_vl++;
        }
    }
    assert(tot_vl == 28216);

    ifstream hin("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/holes_bitmasks.txt");
    assert(hin);
    HoleKey hk;
    while (hin >> hk.tag >> hk.wp >> hk.bp >> hk.wr >> hk.br >> hk.uk >> hk.vk) P31_HOLES.insert(hk);
    assert(P31_HOLES.size() == 1075);

    cout << "Loaded VLEFT=" << tot_vl << ", P31_HOLES=" << P31_HOLES.size() << " (J involutions verified).\n" << flush;
}

static bool is_p31_hole_direct(const string& tstr, U wp, U bp, U wr, U br, U uk, U vk) {
    return P31_HOLES.count({tstr, wp, bp, wr, br, uk, vk}) != 0;
}
static bool is_p31_hole_J(int tu, int tl, U wp, U bp, U wr, U br, U uk, U vk) {
    // J reflects (wp, bp, wr, br, uk, vk) -> (J(bp), J(wp), J(br), J(wr), J(vk), J(uk)) with tag (tl, tu)!
    string jtstr = string(1, '0' + tl) + char('0' + tu);
    return P31_HOLES.count({jtstr, J_bb(bp), J_bb(wp), J_bb(br), J_bb(wr), J_bb(vk), J_bb(uk)}) != 0;
}

struct Frame3e {
    int raw;
    int mask = 0;
    int sq[36];
    int ix[64];
    U adj[36] = {};
    U safe_u = 0, safe_v = 0;
    U ban = 0;
    int req_corn[2] = {-1, -1}; // up to 2 corner slot indices; EACH must be occupied by (u == c || v == c)!
    U wp = 0, bp = 0, wr = 0, br = 0;
    vector<pair<int, int>> next[2];
    bool have[2][K1296] = {};
};

struct Out3e {
    long long targets = 0, misses_d0 = 0, seeds = 0;
    long long d1_cap = 0, d1_lose = 0, d1_chk = 0;
    long long d1_bfs = 0, d1_w4_3ply = 0, d1_w4_4ply = 0, d1_p31 = 0;
    long long d2_parents = 0, d2_cap = 0, d2_lose = 0, d2_chk = 0, d2_p31 = 0;
    long long fail = 0;
    vector<string> fail_lines;
};

static Position build_pos3e(const Frame3e& f, int ui, int vi, int turn_int, int tu, int tl) {
    Position p = Position::empty();
    p.put_piece(E1, WHITE, KING); p.put_piece(E8, BLACK, KING);
    p.put_piece(D1, WHITE, QUEEN); p.put_piece(D8, BLACK, QUEEN);
    p.put_piece(C1, WHITE, BISHOP); p.put_piece(F1, WHITE, BISHOP);
    p.put_piece(C8, BLACK, BISHOP); p.put_piece(F8, BLACK, BISHOP);
    U m;
    m = f.wp; while (m) p.put_piece(pop_lsb(m), WHITE, PAWN);
    m = f.bp; while (m) p.put_piece(pop_lsb(m), BLACK, PAWN);
    m = f.wr; while (m) p.put_piece(pop_lsb(m), WHITE, ROOK);
    m = f.br; while (m) p.put_piece(pop_lsb(m), BLACK, ROOK);
    p.put_piece(f.sq[ui], BLACK, KNIGHT);
    p.put_piece(f.sq[vi], WHITE, KNIGHT);
    p.turn = (turn_int == 1) ? WHITE : BLACK;
    p.castling = req_cr(tu, tl);
    p.ep_square = NO_SQ;
    return p;
}

static void run_bfs_3e(vector<Frame3e>& F, deque<tuple<int, int, int, int>>& q) {
    while (!q.empty()) {
        auto [fi, turn, u, v] = q.front(); q.pop_front();
        const auto& f = F[fi];
        auto push_st = [&](int nfi, int nt, int nu, int nv) {
            auto& nf = F[nfi];
            if (nu == nv || !(nf.safe_u & bit(nu)) || !(nf.safe_v & bit(nv))) return;
            int k = nu * 36 + nv;
            if (!nf.have[nt][k]) { nf.have[nt][k] = true; q.push_back({nfi, nt, nu, nv}); }
        };
        if (turn == 0) {
            U dest = f.adj[u] & f.safe_u & ~bit(v);
            while (dest) { int nu = pop_lsb(dest); push_st(fi, 1, nu, v); }
        } else {
            U dest = f.adj[v] & f.safe_v & ~bit(u);
            while (dest) { int nv = pop_lsb(dest); push_st(fi, 0, u, nv); }
        }
        for (auto [nfi, slot] : f.next[turn]) {
            if (slot != u && slot != v) {
                const auto& nf = F[nfi];
                push_st(nfi, 1 - turn, nf.ix[f.sq[u]], nf.ix[f.sq[v]]);
            }
        }
    }
}

// =====================================================================
// Phase 0: Pre-D Immediate-at-C2 filter (C1 = C_U excluded, C2 = C_L unexcluded, turn = 0!)
// (Exact J-duality across all 16 pairs covers C1 = C_L excluded, C2 = C_U unexcluded at turn = 1!)
// =====================================================================
struct Job3e {
    string name;
    int t, tu, tl;
    int XU, YU, XL, YL;
    int mode; // 0 = immC2, 1 = Nh8-f7 unlock, 2 = Post-D Mode 1, 3 = Post-D Y_U->Y_U-8, 4 = Post-D Y_L->Y_L+8
    int d;
};

static Out3e run_imm_c2_3e(const Job3e& J) {
    Out3e gs;
    int tag[2] = {J.tu, J.tl};
    uint8_t req = req_cr(J.tu, J.tl);
    bool cu_a7 = (J.XU == 48), cu_h7 = (J.XU == 55), cu_f7 = (J.XU == 53);
    bool cu_trap_a8 = cu_a7 && (J.tu != 1);
    bool cu_trap_h8 = cu_h7 && (J.tu != 2);
    bool cl_a2 = (J.XL == 8),  cl_h2 = (J.XL == 15), cl_f2 = (J.XL == 13);
    if (cu_f7) assert(J.tu != 0);
    if (cl_a2) assert(J.tl != 1);
    if (cl_h2) assert(J.tl != 2);
    if (cl_f2) assert(J.tl == 0);

    vector<Frame3e> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);
    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int n = dig(m, j);
            if (tag[j/2] == 1 + j%2 && n != 0 && n != 2) ok = false;
            if (j == 0 && cu_a7) { if (cu_trap_a8 ? (n != 1) : (n != 0)) ok = false; }
            if (j == 1 && cu_h7) { if (cu_trap_h8 ? (n != 1) : (n != 0)) ok = false; }
            if (j == 2 && cl_a2 && n != 0 && n != 1) ok = false;
            if (j == 3 && cl_h2 && n != 0 && n != 1) ok = false;
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                if (!tag[j]) ok = false;
                if (!j && cu_f7) ok = false;
                if (j && cl_f2) ok = false;
            }
        }
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7), br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
        bp ^= bit(J.XU); bp |= bit(J.YU);
        wp ^= bit(J.XL); wp |= bit(J.YL);
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            U& pw = (j < 2) ? bp : wp;
            U& rk = (j < 2) ? br : wr;
            bool wing_x = (j == 0 && cu_a7) || (j == 1 && cu_h7) || (j == 2 && cl_a2) || (j == 3 && cl_h2);
            if (wing_x) {
                if (n == 1) rk ^= bit(h) | bit(h^1);
            } else {
                if (n >= 2) { pw ^= bit(h^8) | bit(h^16); f.mask |= (1 << j); }
                if (n == 1 || n == 3) rk ^= bit(h) | bit(h^1);
                if (n == 4) rk ^= bit(h) | bit(h^8);
            }
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                int fh = j ? 13 : 53, fs = j ? 21 : 45;
                U& pw = j ? wp : bp;
                pw ^= bit(fh) | bit(fs);
                f.mask |= (16 << j);
            }
        }
        U occ = fixed_other | wp | bp | wr | br;
        assert(std::popcount(occ) == 28);
        f.wp = wp; f.bp = bp; f.wr = wr; f.br = br;
        fill(f.ix, f.ix + 64, -1);
        int cnt = 0;
        for (int sq = 0; sq < 64; sq++) if (!(occ & bit(sq))) { f.sq[cnt] = sq; f.ix[sq] = cnt++; }
        assert(cnt == 36);
        for (int i = 0; i < 36; i++) {
            int p = f.sq[i];
            if (!(jump64[p] & bit(4))) f.safe_u |= bit(i);
            if (!(jump64[p] & bit(60))) f.safe_v |= bit(i);
            for (int j = 0; j < 36; j++) if (jump64[p] & bit(f.sq[j])) f.adj[i] |= bit(j);
        }
        if (cu_trap_a8) { assert(f.ix[56] >= 0); f.req_corn[0] = f.ix[56]; }
        if (cu_trap_h8) { assert(f.ix[63] >= 0); f.req_corn[0] = f.ix[63]; }
        if (cl_a2 && f.ix[0] >= 0) f.ban |= bit(f.ix[0]);
        if (cl_h2 && f.ix[7] >= 0) f.ban |= bit(f.ix[7]);

        auto add_edge = [&](int side, int nm, int dest_sq) {
            if (nm >= 0 && nm < 2500 && idx[nm] >= 0 && f.ix[dest_sq] >= 0)
                f.next[side].push_back({idx[nm], f.ix[dest_sq]});
        };
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j), r = P5[j], side = j / 2;
            if ((j == 0 && cu_a7) || (j == 1 && cu_h7)) continue;
            if ((j == 2 && cl_a2) || (j == 3 && cl_h2)) {
                if (n == 0) add_edge(side, m + r, h^1);
                if (n == 1) add_edge(side, m - r, h);
                continue;
            }
            if (n < 2) add_edge(side, m + 2*r, h^16);
            if (tag[side] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(side, m + r, h^1);
            if (n == 1 || n == 3) add_edge(side, m - r, h);
            if (n == 2) add_edge(side, m + 2*r, h^8);
            if (n == 4) add_edge(side, m - 2*r, h);
        }
        for (int j = 0; j < 2; j++) {
            int fh = j ? 13 : 53, fs = j ? 21 : 45;
            if (!tag[j] || (!j && cu_f7) || (j && cl_f2)) continue;
            if (!((m / 625 >> j) & 1)) add_edge(j, m + (625 << j), fs);
        }
    }

    deque<tuple<int, int, int, int>> q;
    auto visit = [&](int fi, int turn, int u, int v) {
        auto& f = F[fi];
        if (u == v || !(f.safe_u & bit(u)) || !(f.safe_v & bit(v))) return;
        int k = u * 36 + v;
        if (!f.have[turn][k]) { f.have[turn][k] = true; q.push_back({fi, turn, u, v}); }
    };

    // Seed from `J(pawn31(C_L))` (undoing C_U: restore XU pawn, clear YU, 2nd White knight on YU, turn = 0!):
    //   1-ply `1. U: XU x YU` -> turn = 1!
    //   2-ply `1. U: XU x YU, 2. L: N(v_alt -> v)` -> DIRECT turn = 0!
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        int ixu = f.ix[J.XU]; assert(ixu >= 0);
        int ixl = f.ix[J.XL];
        if (jump64[60] & bit(J.YU)) continue; // 2nd White knight on YU cannot check e8
        U bp_pre = (f.bp ^ bit(J.YU)) | bit(J.XU);
        for (int u = 0; u < 36; u++) {
            if (!(f.safe_u & bit(u)) || u == ixu || (ixl >= 0 && u == ixl) || (f.ban & bit(u))) continue;
            U u_bb = bit(f.sq[u]);
            for (int v = 0; v < 36; v++) {
                if (u == v || !(f.safe_v & bit(v)) || v == ixu || (ixl >= 0 && v == ixl) || (f.ban & bit(v))) continue;
                U vk_pre = bit(f.sq[v]) | bit(J.YU);
                if (is_p31_hole_J(J.tu, J.tl, f.wp, bp_pre, f.wr, f.br, u_bb, vk_pre)) continue;
                // 1-ply -> turn = 1!
                visit(fi, 1, u, v); gs.seeds++;
                // 2-ply -> turn = 0! (White knight v moves v -> nv AFTER XU x YU; note nv can even be XU!)
                U dst = f.adj[v] & f.safe_v & ~bit(u);
                while (dst) { int nv = pop_lsb(dst); visit(fi, 0, u, nv); gs.seeds++; }
            }
        }
    }

    run_bfs_3e(F, q);

    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        for (int u = 0; u < 36; u++) {
            if (!(f.safe_u & bit(u)) || (f.ban & bit(u))) continue;
            for (int v = 0; v < 36; v++) {
                if (u == v || !(f.safe_v & bit(v)) || (f.ban & bit(v))) continue;
                if (f.req_corn[0] >= 0 && u != f.req_corn[0] && v != f.req_corn[0]) continue;
                gs.targets++;
                if (f.have[0][u * 36 + v]) continue;
                gs.misses_d0++;
                // Depth-1 closer (Black to move, turn = 0 -> 1):
                Position pos = build_pos3e(f, u, v, 0, J.tu, J.tl);
                assert(!pos.is_checkmate() && !pos.in_check());
                for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;
                    if (pos.is_capture(mv)) { gs.d1_cap++; continue; }
                    Position nxt = pos.push(mv);
                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }
                    assert(!nxt.is_checkmate());
                    if (nxt.in_check()) {
                        bool has_q = false;
                        for (const Move& mr : nxt.legal_moves()) {
                            if (nxt.is_capture(mr)) continue;
                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }
                        }
                        if (!has_q) { gs.d1_chk++; continue; }
                    }
                    bool closed = false;
                    if (pos.piece_type_at(mv.from) == KNIGHT) {
                        int nu = f.ix[mv.to];
                        if (nu >= 0 && f.have[1][nu * 36 + v]) { gs.d1_bfs++; closed = true; }
                    }
                    if (!closed) {
                        for (auto [nfi, sl] : f.next[0]) {
                            const auto& nf = F[nfi];
                            if (nf.bp == nxt.pieces(BLACK, PAWN) && nf.br == nxt.pieces(BLACK, ROOK)) {
                                int nu = nf.ix[f.sq[u]], nv = nf.ix[f.sq[v]];
                                if (nu >= 0 && nv >= 0 && nf.have[1][nu * 36 + nv]) { gs.d1_bfs++; closed = true; break; }
                            }
                        }
                    }
                    if (!closed) {
                        // Try 3-ply from J(pawn31(C_L)) (`1. U: mv, 2. L: N(q->YU), 3. U: XU x YU`) -> turn = 1!
                        // Wait: C_U is Black's capture, so `mv` is Black's move (`turn: 0->1`), `2. L: N(q->YU)` (`1->0`), `3. U: XU x YU` (`0->1`)!
                        if (mv.from != J.YU && f.sq[u] != J.XU && f.sq[v] != J.XU) {
                            U qc = jump64[J.YU] & ~pos.occ_all & ~bit(J.XU) & ~jump64[60];
                            if (cl_a2) qc &= ~bit(0);
                            if (cl_h2) qc &= ~bit(7);
                            while (qc && !closed) {
                                int qsq = pop_lsb(qc);
                                Position p0 = pos;
                                p0.remove_piece(J.YU); p0.put_piece(J.XU, BLACK, PAWN);
                                p0.put_piece(qsq, WHITE, KNIGHT);
                                p0.turn = BLACK;
                                if (p0.in_check()) continue;
                                if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                  p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                  p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                Move s2(qsq, J.YU), s3(J.XU, J.YU);
                                if (!p0.is_legal(mv)) continue;
                                Position p1 = p0.push(mv);
                                if (!p1.is_legal(s2)) continue;
                                Position p2 = p1.push(s2);
                                if (!p2.is_legal(s3)) continue;
                                Position p3 = p2.push(s3);
                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                                }
                            }
                        }
                    }
                    if (!closed && mv.from == J.YU && mv.to == J.YU - 8 && f.sq[u] != J.XL && f.sq[v] != J.XL) {
                        // 2-ply from pawn31(XU_step x (YU-8)) (`turn = 1`, landing < 40, 0 corner exclusion!):
                        //   `1. L: XL x YL, 2. U: N(u_alt -> u)` -> exact `nxt` (turn = 1)!
                        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
                        int usq = f.sq[u];
                        if (!(jump64[4] & bit(J.YL))) {
                            U adj_u = jump64[usq];
                            while (adj_u && !closed) {
                                int u_alt = pop_lsb(adj_u);
                                if (u_alt == J.XL || u_alt == J.YL || (jump64[4] & bit(u_alt))) continue;
                                Position p0 = nxt;
                                p0.remove_piece(J.YL);
                                p0.remove_piece(usq);
                                if (p0.mailbox[J.XL] != 0 || p0.mailbox[u_alt] != 0) continue;
                                p0.put_piece(J.XL, WHITE, PAWN);
                                p0.put_piece(J.YL, BLACK, KNIGHT);
                                p0.put_piece(u_alt, BLACK, KNIGHT);
                                p0.turn = WHITE;
                                if (p0.in_check()) continue;
                                if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                       p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                       p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                Move s1(J.XL, J.YL), s2(u_alt, usq);
                                if (!p0.is_legal(s1)) continue;
                                Position p1 = p0.push(s1);
                                if (!p1.is_legal(s2)) continue;
                                Position p2 = p1.push(s2);
                                if (p2.board_fen() == nxt.board_fen() && p2.turn == nxt.turn &&
                                    (p2.castling & req) == req && p2.effective_ep_square() == nxt.effective_ep_square()) {
                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                                }
                            }
                        }
                    }
                    if (!closed) {
                        gs.fail++;
                        if (gs.fail_lines.size() < 20) {
                            ostringstream os;
                            os << "IMMC2_3E_FAIL " << J.name << " t=" << J.t << " raw=" << f.raw
                               << " mv=" << mv.to_uci() << " fen=" << nxt.fen();
                            gs.fail_lines.push_back(os.str());
                        }
                    }
                }
            }
        }
    }
    return gs;
}

// =====================================================================
// Phase 1: Pre-D Quiet Corner-Unlock Exit `Nh8-f7` (BOTH escaping colors u & v!)
// (Exact J-duality covers `Nh1-f2` for BOTH colors!)
// =====================================================================
static Out3e run_unlock_3e(const Job3e& J) {
    Out3e gs;
    assert(J.XU == 55 && J.YU == 46 && J.tu == 1);
    int tag[2] = {J.tu, J.tl};
    string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
    uint8_t req = req_cr(J.tu, J.tl);
    bool cl_a2 = (J.XL == 8), cl_h2 = (J.XL == 15), cl_f2 = (J.XL == 13);
    bool cl_trap_a1 = cl_a2 && (J.tl != 1);
    bool cl_trap_h1 = cl_h2 && (J.tl != 2);

    vector<Frame3e> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);
    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        if (dig(m, 1) != 1) ok = false; // Rh8 on g8, h8 empty!
        if (dig(m, 0) != 0 && dig(m, 0) != 2) ok = false; // Ra8 reserved (tu==1)
        if (!((m / 625) & 1)) ok = false; // f7-f6 MUST have stepped!
        for (int j = 2; j < 4; j++) {
            int n = dig(m, j);
            if (tag[1] == 1 + j%2 && n != 0 && n != 2) ok = false;
            if (j == 2 && cl_a2) { if (cl_trap_a1 ? (n != 1) : (n != 0)) ok = false; }
            if (j == 3 && cl_h2) { if (cl_trap_h1 ? (n != 1) : (n != 0)) ok = false; }
        }
        if (((m / 1250) & 1) && (!tag[1] || cl_f2)) ok = false;
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7), br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
        bp ^= bit(J.XU); bp |= bit(J.YU);
        wp ^= bit(J.XL); wp |= bit(J.YL);
        br ^= bit(63) | bit(62);
        if (dig(m, 0) == 2) { bp ^= bit(48) | bit(40); f.mask |= 1; }
        bp ^= bit(53) | bit(45); f.mask |= 16;
        for (int j = 2; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            bool wing_l = (j == 2 && cl_a2) || (j == 3 && cl_h2);
            if (wing_l) {
                if (n == 1) wr ^= bit(h) | bit(h^1);
            } else {
                if (n >= 2) { wp ^= bit(h^8) | bit(h^16); f.mask |= (1 << j); }
                if (n == 1 || n == 3) wr ^= bit(h) | bit(h^1);
                if (n == 4) wr ^= bit(h) | bit(h^8);
            }
        }
        if ((m / 1250) & 1) { wp ^= bit(13) | bit(21); f.mask |= 32; }
        U occ = fixed_other | wp | bp | wr | br;
        assert(std::popcount(occ) == 28);
        f.wp = wp; f.bp = bp; f.wr = wr; f.br = br;
        fill(f.ix, f.ix + 64, -1);
        int cnt = 0;
        for (int sq = 0; sq < 64; sq++) if (!(occ & bit(sq))) { f.sq[cnt] = sq; f.ix[sq] = cnt++; }
        assert(cnt == 36 && f.ix[53] >= 0 && f.ix[63] >= 0);
        for (int i = 0; i < 36; i++) {
            int p = f.sq[i];
            if (!(jump64[p] & bit(4))) f.safe_u |= bit(i);
            if (!(jump64[p] & bit(60))) f.safe_v |= bit(i);
            for (int j = 0; j < 36; j++) if (jump64[p] & bit(f.sq[j])) f.adj[i] |= bit(j);
        }
        if (cl_trap_a1) { assert(f.ix[0] >= 0); f.req_corn[0] = f.ix[0]; }
        if (cl_trap_h1) { assert(f.ix[7] >= 0); f.req_corn[0] = f.ix[7]; }

        auto add_edge = [&](int side, int nm, int dest_sq) {
            if (nm >= 0 && nm < 2500 && idx[nm] >= 0 && f.ix[dest_sq] >= 0)
                f.next[side].push_back({idx[nm], f.ix[dest_sq]});
        };
        if (dig(m, 0) == 0) add_edge(0, m + 2, 40);
        for (int j = 2; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j), r = P5[j];
            if ((j == 2 && cl_a2) || (j == 3 && cl_h2)) continue;
            if (n < 2) add_edge(1, m + 2*r, h^16);
            if (tag[1] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(1, m + r, h^1);
            if (n == 1 || n == 3) add_edge(1, m - r, h);
            if (n == 2) add_edge(1, m + 2*r, h^8);
            if (n == 4) add_edge(1, m - 2*r, h);
        }
        if (tag[1] && !cl_f2 && !((m / 1250) & 1)) add_edge(1, m + 1250, 21);
    }

    deque<tuple<int, int, int, int>> q;
    auto visit = [&](int fi, int turn, int u, int v) {
        auto& f = F[fi];
        if (u == v || !(f.safe_u & bit(u)) || !(f.safe_v & bit(v))) return;
        int k = u * 36 + v;
        if (!f.have[turn][k]) { f.have[turn][k] = true; q.push_back({fi, turn, u, v}); }
    };

    // Seed from `pawn31(h7xg6)` (tu=1, h8 empty -> 100% covered outside P31_HOLES, turn = 1!):
    // Undo C_L (`XL -> YL`): restore XL White pawn, clear YL, 2nd Black knight on YL!
    //   1-ply `1. L: XL x YL` -> turn = 0!
    //   2-ply `1. L: XL x YL, 2. U: N(u_alt -> u)` -> turn = 1!
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        int ixl = f.ix[J.XL], ih8 = f.ix[63], ih7 = f.ix[55]; assert(ixl >= 0 && ih8 >= 0);
        if (jump64[4] & bit(J.YL)) continue; // 2nd Black knight on YL cannot check e1
        U wp_pre = (f.wp ^ bit(J.YL)) | bit(J.XL);
        for (int u = 0; u < 36; u++) {
            if (!(f.safe_u & bit(u)) || u == ixl || u == ih8 || (ih7 >= 0 && u == ih7)) continue;
            U uk_pre = bit(f.sq[u]) | bit(J.YL);
            for (int v = 0; v < 36; v++) {
                if (u == v || !(f.safe_v & bit(v)) || v == ixl || v == ih8 || (ih7 >= 0 && v == ih7)) continue;
                U vk_pre = bit(f.sq[v]);
                if (is_p31_hole_direct(tstr, wp_pre, f.bp, f.wr, f.br, uk_pre, vk_pre)) continue;
                visit(fi, 0, u, v); gs.seeds++;
                U dst = f.adj[u] & f.safe_u & ~bit(v);
                while (dst) { int nu = pop_lsb(dst); visit(fi, 1, nu, v); gs.seeds++; }
            }
        }
    }

    run_bfs_3e(F, q);

    // Check BOTH escaping knight colors:
    //   (1) u == f7 (53), v != h8 (63), turn = 1 (White to move after Black Nh8-f7)
    //   (2) v == f7 (53), u != h8 (63), turn = 0 (Black to move after White Nh8-f7)
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        int if7 = f.ix[53], ih8 = f.ix[63];
        for (int u = 0; u < 36; u++) {
            if (!(f.safe_u & bit(u)) || u == ih8) continue;
            for (int v = 0; v < 36; v++) {
                if (u == v || !(f.safe_v & bit(v)) || v == ih8) continue;
                if (u != if7 && v != if7) continue;
                if (f.req_corn[0] >= 0 && u != f.req_corn[0] && v != f.req_corn[0]) continue;
                int tt = (u == if7) ? 1 : 0;
                gs.targets++;
                if (f.have[tt][u * 36 + v]) continue;
                gs.misses_d0++;
                gs.fail++;
                if (gs.fail_lines.size() < 20) {
                    gs.fail_lines.push_back("UNLOCK_3E_MISS " + J.name + " t=" + to_string(J.t) + " raw=" + to_string(f.raw)
                        + " tt=" + to_string(tt) + " u=" + square_name(f.sq[u]) + " v=" + square_name(f.sq[v]));
                }
            }
        }
    }
    return gs;
}

// =====================================================================
// Phase 2: Post-D Mode 1 (d in 16..47), Mode 2 (YU->YU-8), Mode 3 (YL->YL+8)
// =====================================================================
static Out3e run_postd_3e(const Job3e& J) {
    Out3e gs;
    int tag[2] = {J.tu, J.tl};
    int XU = J.XU, YU = J.YU, XL = J.XL, YL = J.YL, d = J.d;
    int l = (J.mode == 3) ? 0 : (J.mode == 4 ? 1 : (d < 32 ? 1 : 0));
    int s = (J.mode == 3) ? YU : (J.mode == 4 ? YL : ((l ? 8 : 48) + d % 8));

    bool cu_a7 = (XU == 48), cu_h7 = (XU == 55), cu_f7 = (XU == 53);
    bool cl_a2 = (XL == 8),  cl_h2 = (XL == 15), cl_f2 = (XL == 13);
    bool trap_a8 = cu_a7 && (J.tu != 1);
    bool trap_h8 = cu_h7 && (J.tu != 2);
    bool trap_a1 = cl_a2 && (J.tl != 1);
    bool trap_h1 = cl_h2 && (J.tl != 2);

    vector<Frame3e> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);

    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int n = dig(m, j);
            if (tag[j/2] == 1 + j%2 && n != 0 && n != 2) ok = false;
            if (j == 0 && cu_a7) { if (trap_a8 ? (n != 1) : (n != 0)) ok = false; }
            if (j == 1 && cu_h7) { if (trap_h8 ? (n != 1) : (n != 0)) ok = false; }
            if (j == 2 && cl_a2) { if (trap_a1 ? (n != 1) : (n != 0)) ok = false; }
            if (j == 3 && cl_h2) { if (trap_h1 ? (n != 1) : (n != 0)) ok = false; }
            if (J.mode == 2 && (HCORN[j] ^ 8) == s && n < 2) ok = false;
            bool wing_x = (j==0 && cu_a7) || (j==1 && cu_h7) || (j==2 && cl_a2) || (j==3 && cl_h2);
            int p_step = HCORN[j] ^ 16;
            if (!wing_x && (J.mode != 2 || (HCORN[j] ^ 8) != s)) {
                if (n >= 2 && (p_step == YU || p_step == YL || p_step == d)) ok = false;
            }
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                int fh = j ? 13 : 53, fs = j ? 21 : 45;
                if (!tag[j] || (!j && cu_f7) || (j && cl_f2) || (J.mode == 2 && s == fh)) ok = false;
                if (fs == YU || fs == YL || fs == d) ok = false;
            }
        }
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7), br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);

        bp ^= bit(XU); wp ^= bit(XL);
        if (J.mode == 3)      { bp |= bit(d); wp |= bit(YL); }
        else if (J.mode == 4) { bp |= bit(YU); wp |= bit(d); }
        else {
            bp |= bit(YU); wp |= bit(YL);
            if (l) { wp ^= bit(s); wp |= bit(d); }
            else   { bp ^= bit(s); bp |= bit(d); }
        }
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            U& pw = (j < 2) ? bp : wp;
            U& rk = (j < 2) ? br : wr;
            bool wing_x = (j==0 && cu_a7) || (j==1 && cu_h7) || (j==2 && cl_a2) || (j==3 && cl_h2);
            if (wing_x) {
                if (n == 1) rk ^= bit(h) | bit(h^1);
            } else if (J.mode == 2 && (h ^ 8) == s) {
                assert(n >= 2);
                if (n == 3) rk ^= bit(h) | bit(h^1);
                if (n == 4) rk ^= bit(h) | bit(h^8);
            } else {
                if (n >= 2) { pw ^= bit(h^8) | bit(h^16); f.mask |= (1 << j); }
                if (n == 1 || n == 3) rk ^= bit(h) | bit(h^1);
                if (n == 4) rk ^= bit(h) | bit(h^8);
            }
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                int fh = j ? 13 : 53, fs = j ? 21 : 45;
                U& pw = j ? wp : bp;
                pw ^= bit(fh) | bit(fs);
                f.mask |= (16 << j);
            }
        }
        U occ = fixed_other | wp | bp | wr | br;
        assert(std::popcount(occ) == 28);
        f.wp = wp; f.bp = bp; f.wr = wr; f.br = br;
        fill(f.ix, f.ix + 64, -1);
        int cnt = 0;
        for (int sq = 0; sq < 64; sq++) if (!(occ & bit(sq))) { f.sq[cnt] = sq; f.ix[sq] = cnt++; }
        assert(cnt == 36);
        for (int i = 0; i < 36; i++) {
            int p = f.sq[i];
            if (!(jump64[p] & bit(4))) f.safe_u |= bit(i);
            if (!(jump64[p] & bit(60))) f.safe_v |= bit(i);
            for (int j = 0; j < 36; j++) if (jump64[p] & bit(f.sq[j])) f.adj[i] |= bit(j);
        }
        int rc = 0;
        if (trap_a8) { assert(f.ix[56] >= 0); f.req_corn[rc++] = f.ix[56]; }
        if (trap_h8) { assert(f.ix[63] >= 0); f.req_corn[rc++] = f.ix[63]; }
        if (trap_a1) { assert(f.ix[0]  >= 0); f.req_corn[rc++] = f.ix[0];  }
        if (trap_h1) { assert(f.ix[7]  >= 0); f.req_corn[rc++] = f.ix[7];  }
        assert(rc <= 2);

        if (J.mode == 3)      f.ban = bit(f.ix[YU]);
        else if (J.mode == 4) f.ban = bit(f.ix[YL]);
        else {
            U bsq = compute_w4_ban(s, d, tag[l]);
            for (int qsq = 0; qsq < 64; qsq++) if ((bsq & bit(qsq)) && f.ix[qsq] >= 0) f.ban |= bit(f.ix[qsq]);
        }

        auto add_edge = [&](int side, int nm, int dest_sq) {
            assert(nm >= 0 && nm < 2500 && idx[nm] >= 0 && f.ix[dest_sq] >= 0);
            f.next[side].push_back({idx[nm], f.ix[dest_sq]});
        };
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j), r = P5[j], side = j / 2;
            bool wing_x = (j==0 && cu_a7) || (j==1 && cu_h7) || (j==2 && cl_a2) || (j==3 && cl_h2);
            if (wing_x) continue;
            bool is_s = (J.mode == 2 && (h ^ 8) == s);
            if (!is_s && n < 2) {
                int step_to = h ^ 16;
                if (step_to != YU && step_to != YL && step_to != d && idx[m + 2*r] >= 0) add_edge(side, m + 2*r, step_to);
            }
            if (tag[side] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(side, m + r, h^1);
            if (n == 1 || n == 3) add_edge(side, m - r, h);
            if (n == 2) add_edge(side, m + 2*r, h^8);
            if (n == 4) add_edge(side, m - 2*r, h);
        }
        for (int j = 0; j < 2; j++) {
            int fh = j ? 13 : 53, fs = j ? 21 : 45;
            if (!tag[j] || (!j && cu_f7) || (j && cl_f2) || (J.mode == 2 && s == fh)) continue;
            if (!((m / 625 >> j) & 1) && fs != YU && fs != YL && fs != d && idx[m + (625 << j)] >= 0)
                add_edge(j, m + (625 << j), fs);
        }
    }

    deque<tuple<int, int, int, int>> q;
    auto visit = [&](int fi, int turn, int u, int v) {
        auto& f = F[fi];
        if (u == v || !(f.safe_u & bit(u)) || !(f.safe_v & bit(v))) return;
        int k = u * 36 + v;
        if (!f.have[turn][k]) { f.have[turn][k] = true; q.push_back({fi, turn, u, v}); }
    };

    // === STRICT SINGLE-TURN DIRECT TARGET-TURN SEEDING ===
    if (J.mode == 2) {
        U w4_ban_sq = compute_w4_ban(s, d, tag[l]);
        int jt = J.tl * 10 + J.tu;
        int jxl = J_sq(XL), jyl = J_sq(YL), jd = J_sq(d);
        auto it_vlu = VLEFT.find({J.t, XU, YU, d});
        const auto* vlu = (it_vlu != VLEFT.end()) ? &it_vlu->second : nullptr;
        auto it_vll = VLEFT.find({jt, jxl, jyl, jd});
        const auto* vll = (it_vll != VLEFT.end()) ? &it_vll->second : nullptr;

        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            int ixl = f.ix[XL], ixu = f.ix[XU]; assert(ixl >= 0 && ixu >= 0);
            int jraw = J_raw(f.raw);
            // --- Channel A: Undo C_L (`XL -> YL`), seed from `wave4/late(t, XU, YU, d)` (2 U + 1 L) ---
            {
                U wp_w4 = (f.wp ^ bit(YL)) | bit(XL);
                U w4_occ = wp_w4 | f.bp | f.wr | f.br |
                           bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
                if (l == 1) {
                    // wave4/late at turn=0 (Black): 2-ply `1. U: N(q->YL), 2. L: XL x YL` -> DIRECT turn = 0!
                    U q_cands = jump64[YL] & ~w4_occ & ~w4_ban_sq & ~jump64[4];
                    if (q_cands) {
                        for (int u = 0; u < 36; u++) {
                            if (!(f.safe_u & bit(u)) || u == ixl || (f.ban & bit(u))) continue;
                            int usq = f.sq[u];
                            for (int v = 0; v < 36; v++) {
                                if (u == v || !(f.safe_v & bit(v)) || v == ixl || (f.ban & bit(v))) continue;
                                int vsq = f.sq[v];
                                if (trap_a8 && usq != 56 && vsq != 56 && !(q_cands & bit(56))) continue;
                                if (trap_h8 && usq != 63 && vsq != 63 && !(q_cands & bit(63))) continue;
                                U qc = q_cands & ~bit(usq) & ~bit(vsq);
                                while (qc) {
                                    int qsq = pop_lsb(qc);
                                    if (trap_a8 && usq != 56 && vsq != 56 && qsq != 56) continue;
                                    if (trap_h8 && usq != 63 && vsq != 63 && qsq != 63) continue;
                                    U u_bb = bit(usq) | bit(qsq);
                                    if (vlu && vlu->count({f.raw, u_bb, vsq})) continue;
                                    visit(fi, 0, u, v); gs.seeds++; break;
                                }
                            }
                        }
                    }
                } else {
                    // l == 0: wave4/late at turn=1 (White), 2nd Black knight sits ON YL:
                    //   1-ply `1. L: XL x YL` -> turn = 0;
                    //   2-ply `1. L: XL x YL, 2. U: N(u_alt -> u)` -> DIRECT turn = 1!
                    if (!(w4_ban_sq & bit(YL)) && !(jump64[4] & bit(YL))) {
                        for (int u = 0; u < 36; u++) {
                            if (!(f.safe_u & bit(u)) || u == ixl || (f.ban & bit(u))) continue;
                            int usq = f.sq[u];
                            for (int v = 0; v < 36; v++) {
                                if (u == v || !(f.safe_v & bit(v)) || v == ixl || (f.ban & bit(v))) continue;
                                int vsq = f.sq[v];
                                if (trap_a8 && usq != 56 && vsq != 56) continue;
                                if (trap_h8 && usq != 63 && vsq != 63) continue;
                                U u_bb = bit(usq) | bit(YL);
                                if (vlu && vlu->count({f.raw, u_bb, vsq})) continue;
                                visit(fi, 0, u, v); gs.seeds++;
                                U dst = f.adj[u] & f.safe_u & ~bit(v);
                                while (dst) { int nu = pop_lsb(dst); visit(fi, 1, nu, v); gs.seeds++; }
                            }
                        }
                    }
                }
            }
            // --- Channel B: Undo C_U (`XU -> YU`), seed from `J(wave4/late(J(t), J(XL), J(YL), J(d)))` (1 U + 2 L) ---
            {
                U bp_w4 = (f.bp ^ bit(YU)) | bit(XU);
                U w4_occ = f.wp | bp_w4 | f.wr | f.br |
                           bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
                if (l == 0) {
                    // J(wave4/late) at turn=1 (White): 2-ply `1. L: N(q->YU), 2. U: XU x YU` -> DIRECT turn = 1!
                    U q_cands = jump64[YU] & ~w4_occ & ~w4_ban_sq & ~jump64[60];
                    if (q_cands) {
                        for (int u = 0; u < 36; u++) {
                            if (!(f.safe_u & bit(u)) || u == ixu || (f.ban & bit(u))) continue;
                            int usq = f.sq[u];
                            for (int v = 0; v < 36; v++) {
                                if (u == v || !(f.safe_v & bit(v)) || v == ixu || (f.ban & bit(v))) continue;
                                int vsq = f.sq[v];
                                if (trap_a1 && usq != 0 && vsq != 0 && !(q_cands & bit(0))) continue;
                                if (trap_h1 && usq != 7 && vsq != 7 && !(q_cands & bit(7))) continue;
                                U qc = q_cands & ~bit(usq) & ~bit(vsq);
                                while (qc) {
                                    int qsq = pop_lsb(qc);
                                    if (trap_a1 && usq != 0 && vsq != 0 && qsq != 0) continue;
                                    if (trap_h1 && usq != 7 && vsq != 7 && qsq != 7) continue;
                                    // Under J: Lower knights {vsq, qsq} become Upper pair J({vsq, qsq}); Upper knight usq becomes Lower J(usq)!
                                    U j_ubb = bit(J_sq(vsq)) | bit(J_sq(qsq));
                                    int j_vsq = J_sq(usq);
                                    if (vll && vll->count({jraw, j_ubb, j_vsq})) continue;
                                    visit(fi, 1, u, v); gs.seeds++; break;
                                }
                            }
                        }
                    }
                } else {
                    // l == 1: J(wave4/late) at turn=0 (Black), 2nd White knight sits ON YU:
                    //   1-ply `1. U: XU x YU` -> turn = 1;
                    //   2-ply `1. U: XU x YU, 2. L: N(v_alt -> v)` -> DIRECT turn = 0!
                    if (!(w4_ban_sq & bit(YU)) && !(jump64[60] & bit(YU))) {
                        for (int u = 0; u < 36; u++) {
                            if (!(f.safe_u & bit(u)) || u == ixu || (f.ban & bit(u))) continue;
                            int usq = f.sq[u];
                            for (int v = 0; v < 36; v++) {
                                if (u == v || !(f.safe_v & bit(v)) || v == ixu || (f.ban & bit(v))) continue;
                                int vsq = f.sq[v];
                                if (trap_a1 && usq != 0 && vsq != 0) continue;
                                if (trap_h1 && usq != 7 && vsq != 7) continue;
                                U j_ubb = bit(J_sq(vsq)) | bit(J_sq(YU));
                                int j_vsq = J_sq(usq);
                                if (vll && vll->count({jraw, j_ubb, j_vsq})) continue;
                                visit(fi, 1, u, v); gs.seeds++;
                                U dst = f.adj[v] & f.safe_v & ~bit(u);
                                while (dst) { int nv = pop_lsb(dst); visit(fi, 0, u, nv); gs.seeds++; }
                            }
                        }
                    }
                }
            }
        }
    } else if (J.mode == 3) {
        // Displaced Upper push `YU -> YU-8`, target turn = 1!
        // Undo C_L -> enlarged stepped `pawn31(XU_step x d)` (landing d < 40, 0 corner suppression, excluding P31_HOLES, turn = 1)!
        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            int ixl = f.ix[XL]; assert(ixl >= 0);
            if (jump64[4] & bit(YL)) continue;
            U wp_pre = (f.wp ^ bit(YL)) | bit(XL);
            for (int u = 0; u < 36; u++) {
                if (!(f.safe_u & bit(u)) || u == ixl) continue;
                U uk_pre = bit(f.sq[u]) | bit(YL);
                for (int v = 0; v < 36; v++) {
                    if (u == v || !(f.safe_v & bit(v)) || v == ixl) continue;
                    U vk_pre = bit(f.sq[v]);
                    if (is_p31_hole_direct(tstr, wp_pre, f.bp, f.wr, f.br, uk_pre, vk_pre)) continue;
                    visit(fi, 0, u, v); gs.seeds++;
                    U dst = f.adj[u] & f.safe_u & ~bit(v);
                    while (dst) { int nu = pop_lsb(dst); visit(fi, 1, nu, v); gs.seeds++; }
                }
            }
        }
    } else if (J.mode == 4) {
        // Displaced Lower push `YL -> YL+8`, target turn = 0!
        // Undo C_U -> J(enlarged stepped `pawn31`) (excluding J(P31_HOLES), turn = 0)!
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            int ixu = f.ix[XU]; assert(ixu >= 0);
            if (jump64[60] & bit(YU)) continue;
            U bp_pre = (f.bp ^ bit(YU)) | bit(XU);
            for (int u = 0; u < 36; u++) {
                if (!(f.safe_u & bit(u)) || u == ixu) continue;
                U uk_pre = bit(f.sq[u]);
                for (int v = 0; v < 36; v++) {
                    if (u == v || !(f.safe_v & bit(v)) || v == ixu) continue;
                    U vk_pre = bit(f.sq[v]) | bit(YU);
                    if (is_p31_hole_J(J.tu, J.tl, f.wp, bp_pre, f.wr, f.br, uk_pre, vk_pre)) continue;
                    visit(fi, 1, u, v); gs.seeds++;
                    U dst = f.adj[v] & f.safe_v & ~bit(u);
                    while (dst) { int nv = pop_lsb(dst); visit(fi, 0, u, nv); gs.seeds++; }
                }
            }
        }
    }

    run_bfs_3e(F, q);

    // === TALLY TARGETS & CLEAN-ROOM D1 CLOSER ===
    int target_turn = 1 - l;
    uint8_t req = req_cr(J.tu, J.tl);
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        for (int u = 0; u < 36; u++) {
            if (!(f.safe_u & bit(u)) || (f.ban & bit(u))) continue;
            for (int v = 0; v < 36; v++) {
                if (u == v || !(f.safe_v & bit(v)) || (f.ban & bit(v))) continue;
                if (f.req_corn[0] >= 0 && u != f.req_corn[0] && v != f.req_corn[0]) continue;
                if (f.req_corn[1] >= 0 && u != f.req_corn[1] && v != f.req_corn[1]) continue;
                gs.targets++;
                if (f.have[target_turn][u * 36 + v]) continue;
                gs.misses_d0++;
                // Check Depth 1 in clean_chess.hpp!
                Position pos = build_pos3e(f, u, v, target_turn, J.tu, J.tl);
                assert(!pos.is_checkmate() && !pos.in_check());
                for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;
                    if (pos.is_capture(mv)) { gs.d1_cap++; continue; }
                    Position nxt = pos.push(mv);
                    if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }
                    assert(!nxt.is_checkmate());
                    if (nxt.in_check()) {
                        bool has_q = false;
                        for (const Move& mr : nxt.legal_moves()) {
                            if (nxt.is_capture(mr)) continue;
                            if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }
                        }
                        if (!has_q) { gs.d1_chk++; continue; }
                    }
                    bool closed = false;
                    PieceType pt = pos.piece_type_at(mv.from);
                    if (pt == KNIGHT) {
                        int nsq = f.ix[mv.to];
                        int nu = (target_turn == 0) ? nsq : u;
                        int nv = (target_turn == 1) ? nsq : v;
                        if (nsq >= 0 && f.have[1 - target_turn][nu * 36 + nv]) { gs.d1_bfs++; closed = true; }
                    }
                    if (!closed && (pt == ROOK || pt == PAWN)) {
                        for (auto [nfi, sl] : f.next[target_turn]) {
                            const auto& nf = F[nfi];
                            if (nf.wp == nxt.pieces(WHITE, PAWN) && nf.bp == nxt.pieces(BLACK, PAWN) &&
                                nf.wr == nxt.pieces(WHITE, ROOK) && nf.br == nxt.pieces(BLACK, ROOK)) {
                                int nu = nf.ix[f.sq[u]], nv = nf.ix[f.sq[v]];
                                if (nu >= 0 && nv >= 0 && nf.have[1 - target_turn][nu * 36 + nv]) {
                                    gs.d1_bfs++; closed = true; break;
                                }
                            }
                        }
                    }
                    // 3-ply from wave4/late (for Mode 1)
                    if (!closed && J.mode == 2) {
                        U w4_ban_sq = compute_w4_ban(s, d, tag[l]);
                        int usq = f.sq[u], vsq = f.sq[v];
                        if (target_turn == 0 && mv.from != YU && usq != XU && vsq != XU) {
                            // Undo C_U -> J(wave4/late) at turn=0: `1. U: mv, 2. L: N(q->YU), 3. U: XU x YU` -> turn=1!
                            int jt = J.tl * 10 + J.tu, jraw = J_raw(f.raw);
                            auto it_vll = VLEFT.find({jt, J_sq(XL), J_sq(YL), J_sq(d)});
                            const auto* vll = (it_vll != VLEFT.end()) ? &it_vll->second : nullptr;
                            U qc = jump64[YU] & ~pos.occ_all & ~bit(XU) & ~w4_ban_sq & ~jump64[60];
                            while (qc && !closed) {
                                int qsq = pop_lsb(qc);
                                if (trap_a1 && usq != 0 && vsq != 0 && qsq != 0) continue;
                                if (trap_h1 && usq != 7 && vsq != 7 && qsq != 7) continue;
                                if (vll && vll->count({jraw, bit(J_sq(vsq)) | bit(J_sq(qsq)), J_sq(usq)})) continue;
                                Position p0 = pos;
                                p0.remove_piece(YU); p0.put_piece(XU, BLACK, PAWN); p0.put_piece(qsq, WHITE, KNIGHT);
                                p0.turn = BLACK;
                                if (p0.in_check() || !p0.is_legal(mv)) continue;
                                Position p1 = p0.push(mv);
                                Move s2(qsq, YU), s3(XU, YU);
                                if (!p1.is_legal(s2)) continue;
                                Position p2 = p1.push(s2);
                                if (!p2.is_legal(s3)) continue;
                                Position p3 = p2.push(s3);
                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                    SA63_W4_QUERIES++;
                                    if (!sa63_valid_w4_raw(jt, J_sq(XL), J_sq(YL), J_sq(d), jraw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3e_w4_j_dom"); }
                                    { string e; int er = sa63_encode_w4_pos(p0.mirror(), jt, J_sq(XL), J_sq(YL), J_sq(d), e);
                                      if (er != jraw) { SA63_W4_BAD_RAW++; sa63_warn("3e_w4_j_raw " + e); } }
                                    gs.d1_w4_3ply++; closed = true; break;
                                }
                            }
                        } else if (target_turn == 1 && mv.from != YL && usq != XL && vsq != XL) {
                            // Undo C_L -> wave4/late at turn=1: `1. L: mv, 2. U: N(q->YL), 3. L: XL x YL` -> turn=0!
                            auto it_vlu = VLEFT.find({J.t, XU, YU, d});
                            const auto* vlu = (it_vlu != VLEFT.end()) ? &it_vlu->second : nullptr;
                            U qc = jump64[YL] & ~pos.occ_all & ~bit(XL) & ~w4_ban_sq & ~jump64[4];
                            while (qc && !closed) {
                                int qsq = pop_lsb(qc);
                                if (trap_a8 && usq != 56 && vsq != 56 && qsq != 56) continue;
                                if (trap_h8 && usq != 63 && vsq != 63 && qsq != 63) continue;
                                if (vlu && vlu->count({f.raw, bit(usq) | bit(qsq), vsq})) continue;
                                Position p0 = pos;
                                p0.remove_piece(YL); p0.put_piece(XL, WHITE, PAWN); p0.put_piece(qsq, BLACK, KNIGHT);
                                p0.turn = WHITE;
                                if (p0.in_check() || !p0.is_legal(mv)) continue;
                                Position p1 = p0.push(mv);
                                Move s2(qsq, YL), s3(XL, YL);
                                if (!p1.is_legal(s2)) continue;
                                Position p2 = p1.push(s2);
                                if (!p2.is_legal(s3)) continue;
                                Position p3 = p2.push(s3);
                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                    SA63_W4_QUERIES++;
                                    if (!sa63_valid_w4_raw(J.t, XU, YU, d, f.raw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3e_w4_d_dom"); }
                                    { string e; int er = sa63_encode_w4_pos(p0, J.t, XU, YU, d, e);
                                      if (er != f.raw) { SA63_W4_BAD_RAW++; sa63_warn("3e_w4_d_raw " + e); } }
                                    gs.d1_w4_3ply++; closed = true; break;
                                }
                            }
                        }
                    }
                    // 3-ply from pawn31 (for Mode 3: target_turn=1, White moves `mv`, then `2. U: N(q->YL), 3. L: XL x YL`!)
                    // or Mode 4 (target_turn=0, Black moves `mv`, then `2. L: N(q->YU), 3. U: XU x YU`!)
                    if (!closed && J.mode == 3 && mv.from != YL && f.sq[u] != XL && f.sq[v] != XL) {
                        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
                        U qc = jump64[YL] & ~pos.occ_all & ~bit(XL) & ~jump64[4];
                        while (qc && !closed) {
                            int qsq = pop_lsb(qc);
                            Position p0 = pos;
                            p0.remove_piece(YL); p0.put_piece(XL, WHITE, PAWN); p0.put_piece(qsq, BLACK, KNIGHT);
                            p0.turn = WHITE;
                            if (p0.in_check()) continue;
                            if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                   p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                   p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                            if (!p0.is_legal(mv)) continue;
                            Position p1 = p0.push(mv);
                            Move s2(qsq, YL), s3(XL, YL);
                            if (!p1.is_legal(s2)) continue;
                            Position p2 = p1.push(s2);
                            if (!p2.is_legal(s3)) continue;
                            Position p3 = p2.push(s3);
                            if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                            }
                        }
                    }
                    if (!closed && J.mode == 4 && mv.from != YU && f.sq[u] != XU && f.sq[v] != XU) {
                        U qc = jump64[YU] & ~pos.occ_all & ~bit(XU) & ~jump64[60];
                        while (qc && !closed) {
                            int qsq = pop_lsb(qc);
                            Position p0 = pos;
                            p0.remove_piece(YU); p0.put_piece(XU, BLACK, PAWN); p0.put_piece(qsq, WHITE, KNIGHT);
                            p0.turn = BLACK;
                            if (p0.in_check()) continue;
                            if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                              p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                              p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                            if (!p0.is_legal(mv)) continue;
                            Position p1 = p0.push(mv);
                            Move s2(qsq, YU), s3(XU, YU);
                            if (!p1.is_legal(s2)) continue;
                            Position p2 = p1.push(s2);
                            if (!p2.is_legal(s3)) continue;
                            Position p3 = p2.push(s3);
                            if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                            }
                        }
                    }
                    // Mode 2 (`d in 16..47`) displaced reply (`YU->YU-8` or `YL->YL+8`) -> 4-ply from pawn31 / J(pawn31)!
                    if (!closed && J.mode == 2 && target_turn == 0 && mv.from == YU && mv.to == YU - 8) {
                        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
                        int d_from = s;
                        int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                        if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                        if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21;
                        int usq = f.sq[u], vsq = f.sq[v];
                        if (vsq != XL) {
                            U adj_u = jump64[usq];
                            while (adj_u && !closed) {
                                int u_alt = pop_lsb(adj_u);
                                if (u_alt == XL || u_alt == vsq || u_alt == d_from || (jump64[4] & bit(u_alt))) continue;
                                Position pre = nxt;
                                pre.remove_piece(YL);
                                pre.remove_piece(usq);
                                pre.remove_piece(d);
                                if (pre.mailbox[XL] != 0 || pre.mailbox[d_from] != 0 || pre.mailbox[u_alt] != 0) continue;
                                if (abs(d - d_from) == 16 && pre.mailbox[(d + d_from)/2] != 0) continue;
                                pre.put_piece(XL, WHITE, PAWN);
                                pre.put_piece(d_from, WHITE, PAWN);
                                pre.put_piece(u_alt, BLACK, KNIGHT);
                                pre.turn = WHITE;
                                U qc = jump64[YL] & ~pre.occ_all & ~jump64[4];
                                while (qc && !closed) {
                                    int qsq = pop_lsb(qc);
                                    Position p0 = pre; p0.put_piece(qsq, BLACK, KNIGHT);
                                    if (p0.in_check()) continue;
                                    if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                           p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                           p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                    Move s1[4] = {Move(d_from, d), Move(qsq, YL), Move(XL, YL), Move(u_alt, usq)};
                                    Position cur = p0; bool good = true;
                                    for (int k = 0; k < 4; k++) {
                                        if (!cur.is_legal(s1[k])) { good = false; break; }
                                        cur = cur.push(s1[k]);
                                    }
                                    if (good && cur.board_fen() == nxt.board_fen() && cur.turn == nxt.turn &&
                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt.effective_ep_square()) {
                                        {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                                    }
                                }
                            }
                        }
                    }
                    if (!closed && J.mode == 2 && target_turn == 1 && mv.from == YL && mv.to == YL + 8) {
                        int d_from = s;
                        int wing_s = (s == 48) ? 0 : (s == 55 ? 1 : -1);
                        if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                        if (s == 53 && J.tu != 0 && abs(s - d) == 16) d_from = 45;
                        int usq = f.sq[u], vsq = f.sq[v];
                        if (usq != XU) {
                            U adj_v = jump64[vsq];
                            while (adj_v && !closed) {
                                int v_alt = pop_lsb(adj_v);
                                if (v_alt == XU || v_alt == usq || v_alt == d_from || (jump64[60] & bit(v_alt))) continue;
                                Position pre = nxt;
                                pre.remove_piece(YU);
                                pre.remove_piece(vsq);
                                pre.remove_piece(d);
                                if (pre.mailbox[XU] != 0 || pre.mailbox[d_from] != 0 || pre.mailbox[v_alt] != 0) continue;
                                if (abs(d - d_from) == 16 && pre.mailbox[(d + d_from)/2] != 0) continue;
                                pre.put_piece(XU, BLACK, PAWN);
                                pre.put_piece(d_from, BLACK, PAWN);
                                pre.put_piece(v_alt, WHITE, KNIGHT);
                                pre.turn = BLACK;
                                U qc = jump64[YU] & ~pre.occ_all & ~jump64[60];
                                while (qc && !closed) {
                                    int qsq = pop_lsb(qc);
                                    Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                    if (p0.in_check()) continue;
                                    if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                      p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                      p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                    Move s1[4] = {Move(d_from, d), Move(qsq, YU), Move(XU, YU), Move(v_alt, vsq)};
                                    Position cur = p0; bool good = true;
                                    for (int k = 0; k < 4; k++) {
                                        if (!cur.is_legal(s1[k])) { good = false; break; }
                                        cur = cur.push(s1[k]);
                                    }
                                    if (good && cur.board_fen() == nxt.board_fen() && cur.turn == nxt.turn &&
                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt.effective_ep_square()) {
                                        {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                                    }
                                }
                            }
                        }
                    }
                    // Mode 3 (`YU->YU-8`) with reply `mv == YL -> YL+8`: 2-ply from J(pawn31) with XU opening-stepped!
                    if (!closed && J.mode == 3 && mv.from == YL && mv.to == YL + 8) {
                        int xu_s = XU - 8, yu_s = YU - 8;
                        int vsq = f.sq[v], usq = f.sq[u];
                        if (!(jump64[60] & bit(yu_s)) && usq != xu_s) {
                            U adj_v = jump64[vsq];
                            while (adj_v && !closed) {
                                int v_alt = pop_lsb(adj_v);
                                if (v_alt == xu_s || v_alt == yu_s || v_alt == usq || (jump64[60] & bit(v_alt))) continue;
                                Position p0 = nxt;
                                p0.remove_piece(yu_s);
                                p0.remove_piece(vsq);
                                if (p0.mailbox[xu_s] != 0 || p0.mailbox[v_alt] != 0) continue;
                                p0.put_piece(xu_s, BLACK, PAWN);
                                p0.put_piece(yu_s, WHITE, KNIGHT);
                                p0.put_piece(v_alt, WHITE, KNIGHT);
                                p0.turn = BLACK;
                                if (p0.in_check()) continue;
                                if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                  p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                  p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                Move s1(xu_s, yu_s), s2(v_alt, vsq);
                                if (!p0.is_legal(s1)) continue;
                                Position p1 = p0.push(s1);
                                if (!p1.is_legal(s2)) continue;
                                Position p2 = p1.push(s2);
                                if (p2.board_fen() == nxt.board_fen() && p2.turn == nxt.turn &&
                                    (p2.castling & req) == req && p2.effective_ep_square() == nxt.effective_ep_square()) {
                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                                }
                            }
                        }
                    }
                    // Mode 4 (`YL->YL+8`) with reply `mv == YU -> YU-8`: 2-ply from pawn31 with XL opening-stepped!
                    if (!closed && J.mode == 4 && mv.from == YU && mv.to == YU - 8) {
                        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
                        int xl_s = XL + 8, yl_s = YL + 8;
                        int usq = f.sq[u], vsq = f.sq[v];
                        if (!(jump64[4] & bit(yl_s)) && vsq != xl_s) {
                            U adj_u = jump64[usq];
                            while (adj_u && !closed) {
                                int u_alt = pop_lsb(adj_u);
                                if (u_alt == xl_s || u_alt == yl_s || u_alt == vsq || (jump64[4] & bit(u_alt))) continue;
                                Position p0 = nxt;
                                p0.remove_piece(yl_s);
                                p0.remove_piece(usq);
                                if (p0.mailbox[xl_s] != 0 || p0.mailbox[u_alt] != 0) continue;
                                p0.put_piece(xl_s, WHITE, PAWN);
                                p0.put_piece(yl_s, BLACK, KNIGHT);
                                p0.put_piece(u_alt, BLACK, KNIGHT);
                                p0.turn = WHITE;
                                if (p0.in_check()) continue;
                                if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                       p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                       p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                Move s1(xl_s, yl_s), s2(u_alt, usq);
                                if (!p0.is_legal(s1)) continue;
                                Position p1 = p0.push(s1);
                                if (!p1.is_legal(s2)) continue;
                                Position p2 = p1.push(s2);
                                if (p2.board_fen() == nxt.board_fen() && p2.turn == nxt.turn &&
                                    (p2.castling & req) == req && p2.effective_ep_square() == nxt.effective_ep_square()) {
                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d1_p31");
} gs.d1_p31++; closed = true; break;
                                }
                            }
                        }
                    }
                    // Depth-2 closer for the remaining parity-locked leaves (`m=2` g1/h1 & g8/h8 traps, and `m=3/4` immobile h2/h7/a2/a7 knight)!
                    if (!closed && ((target_turn == 0 && mv.from == YU && mv.to == YU - 8) ||
                                    (target_turn == 1 && mv.from == YL && mv.to == YL + 8))) {
                        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
                        bool all_d2_ok = true;
                        gs.d2_parents++;
                        for (const Move& m2 : nxt.legal_moves()) { if (nxt.is_castling(m2)) SA63_CASTLING_SEEN++;
                            if (nxt.is_capture(m2)) { gs.d2_cap++; continue; }
                            Position nxt2 = nxt.push(m2);
                            if ((nxt2.castling & req) != req) { gs.d2_lose++; continue; }
                            assert(!nxt2.is_checkmate());
                            if (nxt2.in_check()) {
                                bool has_q = false;
                                for (const Move& mr : nxt2.legal_moves()) {
                                    if (nxt2.is_capture(mr)) continue;
                                    if ((nxt2.push(mr).castling & req) == req) { has_q = true; break; }
                                }
                                if (!has_q) { gs.d2_chk++; continue; }
                            }
                            bool ok2 = false;
                            if (target_turn == 0) {
                                // nxt.turn == WHITE, m2 is White move, nxt2.turn == BLACK (0)!
                                // Case A: J.mode == 4 (`YL -> YL+8`, `mv = YU -> YU-8`)
                                if (J.mode == 4) {
                                    int xl_s = XL + 8, yl_s = YL + 8;
                                    // A1: m2 == (YL+8)->(YL+16) -> 2-ply from J(pawn31) (`1. U: (XU-8)x(YU-8), 2. L: m2`)!
                                    if (m2.from == yl_s && m2.to == yl_s + 8 && !(jump64[60] & bit(YU - 8))) {
                                        int xu_s = XU - 8, yu_s = YU - 8;
                                        Position p0 = nxt;
                                        p0.remove_piece(yu_s);
                                        if (p0.mailbox[xu_s] == 0) {
                                            p0.put_piece(xu_s, BLACK, PAWN);
                                            p0.put_piece(yu_s, WHITE, KNIGHT);
                                            p0.turn = BLACK;
                                            if (!p0.in_check() && !is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                                  p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                                  p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) {
                                                Move s1(xu_s, yu_s);
                                                if (p0.is_legal(s1)) {
                                                    Position p1 = p0.push(s1);
                                                    if (p1.is_legal(m2)) {
                                                        Position p2 = p1.push(m2);
                                                        if (p2.board_fen() == nxt2.board_fen() && p2.turn == nxt2.turn &&
                                                            (p2.castling & req) == req && p2.effective_ep_square() == nxt2.effective_ep_square()) {
                                                            {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    // A2: 3-ply from pawn31(XU_step x (YU-8)): `1. L: m2, 2. U: N(q->yl_s), 3. L: xl_s x yl_s`!
                                    if (!ok2 && m2.from != yl_s) {
                                        Position pre = nxt;
                                        pre.remove_piece(yl_s);
                                        if (pre.mailbox[xl_s] == 0) {
                                            pre.put_piece(xl_s, WHITE, PAWN);
                                            pre.turn = WHITE;
                                            U qc = jump64[yl_s] & ~pre.occ_all & ~jump64[4];
                                            while (qc && !ok2) {
                                                int qsq = pop_lsb(qc);
                                                Position p0 = pre; p0.put_piece(qsq, BLACK, KNIGHT);
                                                if (p0.in_check()) continue;
                                                if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                       p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                       p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                Move seq[3] = {m2, Move(qsq, yl_s), Move(xl_s, yl_s)};
                                                Position cur = p0; bool good = true;
                                                for (int k = 0; k < 3; k++) {
                                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                                    cur = cur.push(seq[k]);
                                                }
                                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                }
                                            }
                                        }
                                    }
                                }
                                // Case B: J.mode == 2 (`d in 16..31`, `mv = YU -> YU-8`)
                                if (!ok2 && J.mode == 2) {
                                    int d_from = s;
                                    int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                                    if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                                    if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21;
                                    // B1: m2 == YL -> YL+8 -> 3-ply `1. L: d_from->d, 2. U: N(q->YL+8), 3. L: (XL+8)x(YL+8)`!
                                    if (m2.from == YL && m2.to == YL + 8) {
                                        int xl_s = XL + 8, yl_s = YL + 8;
                                        Position pre = nxt;
                                        pre.remove_piece(YL); pre.remove_piece(d);
                                        if (pre.mailbox[xl_s] == 0 && pre.mailbox[d_from] == 0) {
                                            pre.put_piece(xl_s, WHITE, PAWN); pre.put_piece(d_from, WHITE, PAWN);
                                            pre.turn = WHITE;
                                            U qc = jump64[yl_s] & ~pre.occ_all & ~jump64[4];
                                            while (qc && !ok2) {
                                                int qsq = pop_lsb(qc);
                                                Position p0 = pre; p0.put_piece(qsq, BLACK, KNIGHT);
                                                if (p0.in_check()) continue;
                                                if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                       p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                       p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                Move seq[3] = {Move(d_from, d), Move(qsq, yl_s), Move(xl_s, yl_s)};
                                                Position cur = p0; bool good = true;
                                                for (int k = 0; k < 3; k++) {
                                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                                    cur = cur.push(seq[k]);
                                                }
                                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                }
                                            }
                                        }
                                    }
                                    // B2: m2 == d -> d+8 (e.g. g3-g4) -> 3-ply `1. L: s->d+8, 2. U: N(q->YL), 3. L: XL x YL`!
                                    if (!ok2 && m2.from == d && m2.to == d + 8 && abs(d - s) == 8) {
                                        Position pre = nxt;
                                        pre.remove_piece(YL); pre.remove_piece(d);
                                        if (pre.mailbox[XL] == 0 && pre.mailbox[s] == 0) {
                                            pre.put_piece(XL, WHITE, PAWN); pre.put_piece(s, WHITE, PAWN);
                                            pre.turn = WHITE;
                                            U qc = jump64[YL] & ~pre.occ_all & ~jump64[4];
                                            while (qc && !ok2) {
                                                int qsq = pop_lsb(qc);
                                                Position p0 = pre; p0.put_piece(qsq, BLACK, KNIGHT);
                                                if (p0.in_check()) continue;
                                                if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                       p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                       p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                Move seq[3] = {Move(s, d + 8), Move(qsq, YL), Move(XL, YL)};
                                                Position cur = p0; bool good = true;
                                                for (int k = 0; k < 3; k++) {
                                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                                    cur = cur.push(seq[k]);
                                                }
                                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                }
                                            }
                                        }
                                    }
                                    // B3: 5-ply from pawn31(XU_step x (YU-8)) for ALL other m2 (`1. L: d_from->d, 2. U: q0->q1, 3. L: m2, 4. U: q1->YL, 5. L: XL x YL`)!
                                    if (!ok2 && m2.from != YL) {
                                        Position pre = nxt;
                                        pre.remove_piece(YL); pre.remove_piece(d);
                                        if (pre.mailbox[XL] == 0 && pre.mailbox[d_from] == 0) {
                                            pre.put_piece(XL, WHITE, PAWN); pre.put_piece(d_from, WHITE, PAWN);
                                            pre.turn = WHITE;
                                            U q1c = jump64[YL] & ~pre.occ_all & ~jump64[4];
                                            while (q1c && !ok2) {
                                                int q1 = pop_lsb(q1c);
                                                if (q1 == d || q1 == m2.to) continue;
                                                U q0c = jump64[q1] & ~pre.occ_all & ~jump64[4];
                                                while (q0c && !ok2) {
                                                    int q0 = pop_lsb(q0c);
                                                    if (q0 == d || q0 == m2.to || q0 == YL) continue;
                                                    Position p0 = pre; p0.put_piece(q0, BLACK, KNIGHT);
                                                    if (p0.in_check()) continue;
                                                    if (is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                           p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                           p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                    Move seq[5] = {Move(d_from, d), Move(q0, q1), m2, Move(q1, YL), Move(XL, YL)};
                                                    Position cur = p0; bool good = true;
                                                    for (int k = 0; k < 5; k++) {
                                                        if (!cur.is_legal(seq[k])) { good = false; break; }
                                                        cur = cur.push(seq[k]);
                                                    }
                                                    if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                        {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                // Exact J-dual: target_turn == 1, nxt.turn == BLACK, m2 is Black move, nxt2.turn == WHITE (1)!
                                // Case A': J.mode == 3 (`YU -> YU-8`, `mv = YL -> YL+8`)
                                if (J.mode == 3) {
                                    int xu_s = XU - 8, yu_s = YU - 8;
                                    // A1': m2 == (YU-8)->(YU-16) -> 2-ply from pawn31 (`1. L: (XL+8)x(YL+8), 2. U: m2`)!
                                    if (m2.from == yu_s && m2.to == yu_s - 8 && !(jump64[4] & bit(YL + 8))) {
                                        int xl_s = XL + 8, yl_s = YL + 8;
                                        Position p0 = nxt;
                                        p0.remove_piece(yl_s);
                                        if (p0.mailbox[xl_s] == 0) {
                                            p0.put_piece(xl_s, WHITE, PAWN);
                                            p0.put_piece(yl_s, BLACK, KNIGHT);
                                            p0.turn = WHITE;
                                            if (!p0.in_check() && !is_p31_hole_direct(tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                                       p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                                       p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) {
                                                Move s1(xl_s, yl_s);
                                                if (p0.is_legal(s1)) {
                                                    Position p1 = p0.push(s1);
                                                    if (p1.is_legal(m2)) {
                                                        Position p2 = p1.push(m2);
                                                        if (p2.board_fen() == nxt2.board_fen() && p2.turn == nxt2.turn &&
                                                            (p2.castling & req) == req && p2.effective_ep_square() == nxt2.effective_ep_square()) {
                                                            {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    // A2': 3-ply from J(pawn31): `1. U: m2, 2. L: N(q->yu_s), 3. U: xu_s x yu_s`!
                                    if (!ok2 && m2.from != yu_s) {
                                        Position pre = nxt;
                                        pre.remove_piece(yu_s);
                                        if (pre.mailbox[xu_s] == 0) {
                                            pre.put_piece(xu_s, BLACK, PAWN);
                                            pre.turn = BLACK;
                                            U qc = jump64[yu_s] & ~pre.occ_all & ~jump64[60];
                                            while (qc && !ok2) {
                                                int qsq = pop_lsb(qc);
                                                Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                                if (p0.in_check()) continue;
                                                if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                  p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                  p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                Move seq[3] = {m2, Move(qsq, yu_s), Move(xu_s, yu_s)};
                                                Position cur = p0; bool good = true;
                                                for (int k = 0; k < 3; k++) {
                                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                                    cur = cur.push(seq[k]);
                                                }
                                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                }
                                            }
                                        }
                                    }
                                }
                                // Case B': J.mode == 2 (`d in 32..47`, `mv = YL -> YL+8`)
                                if (!ok2 && J.mode == 2) {
                                    int d_from = s;
                                    int wing_s = (s == 48) ? 0 : (s == 55 ? 1 : -1);
                                    if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                                    if (s == 53 && J.tu != 0 && abs(s - d) == 16) d_from = 45;
                                    // B1': m2 == YU -> YU-8 -> 3-ply `1. U: d_from->d, 2. L: N(q->YU-8), 3. U: (XU-8)x(YU-8)`!
                                    if (m2.from == YU && m2.to == YU - 8) {
                                        int xu_s = XU - 8, yu_s = YU - 8;
                                        Position pre = nxt;
                                        pre.remove_piece(YU); pre.remove_piece(d);
                                        if (pre.mailbox[xu_s] == 0 && pre.mailbox[d_from] == 0) {
                                            pre.put_piece(xu_s, BLACK, PAWN); pre.put_piece(d_from, BLACK, PAWN);
                                            pre.turn = BLACK;
                                            U qc = jump64[yu_s] & ~pre.occ_all & ~jump64[60];
                                            while (qc && !ok2) {
                                                int qsq = pop_lsb(qc);
                                                Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                                if (p0.in_check()) continue;
                                                if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                  p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                  p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                Move seq[3] = {Move(d_from, d), Move(qsq, yu_s), Move(xu_s, yu_s)};
                                                Position cur = p0; bool good = true;
                                                for (int k = 0; k < 3; k++) {
                                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                                    cur = cur.push(seq[k]);
                                                }
                                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                }
                                            }
                                        }
                                    }
                                    // B2': m2 == d -> d-8 -> 3-ply `1. U: s->d-8, 2. L: N(q->YU), 3. U: XU x YU`!
                                    if (!ok2 && m2.from == d && m2.to == d - 8 && abs(d - s) == 8) {
                                        Position pre = nxt;
                                        pre.remove_piece(YU); pre.remove_piece(d);
                                        if (pre.mailbox[XU] == 0 && pre.mailbox[s] == 0) {
                                            pre.put_piece(XU, BLACK, PAWN); pre.put_piece(s, BLACK, PAWN);
                                            pre.turn = BLACK;
                                            U qc = jump64[YU] & ~pre.occ_all & ~jump64[60];
                                            while (qc && !ok2) {
                                                int qsq = pop_lsb(qc);
                                                Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                                if (p0.in_check()) continue;
                                                if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                  p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                  p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                Move seq[3] = {Move(s, d - 8), Move(qsq, YU), Move(XU, YU)};
                                                Position cur = p0; bool good = true;
                                                for (int k = 0; k < 3; k++) {
                                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                                    cur = cur.push(seq[k]);
                                                }
                                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                    {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                }
                                            }
                                        }
                                    }
                                    // B3': 5-ply from J(pawn31) for ALL other m2 (`1. U: d_from->d, 2. L: q0->q1, 3. U: m2, 4. L: q1->YU, 5. U: XU x YU`)!
                                    if (!ok2 && m2.from != YU) {
                                        Position pre = nxt;
                                        pre.remove_piece(YU); pre.remove_piece(d);
                                        if (pre.mailbox[XU] == 0 && pre.mailbox[d_from] == 0) {
                                            pre.put_piece(XU, BLACK, PAWN); pre.put_piece(d_from, BLACK, PAWN);
                                            pre.turn = BLACK;
                                            U q1c = jump64[YU] & ~pre.occ_all & ~jump64[60];
                                            while (q1c && !ok2) {
                                                int q1 = pop_lsb(q1c);
                                                if (q1 == d || q1 == m2.to) continue;
                                                U q0c = jump64[q1] & ~pre.occ_all & ~jump64[60];
                                                while (q0c && !ok2) {
                                                    int q0 = pop_lsb(q0c);
                                                    if (q0 == d || q0 == m2.to || q0 == YU) continue;
                                                    Position p0 = pre; p0.put_piece(q0, WHITE, KNIGHT);
                                                    if (p0.in_check()) continue;
                                                    if (is_p31_hole_J(J.tu, J.tl, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                                      p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                                      p0.pieces(BLACK, KNIGHT), p0.pieces(WHITE, KNIGHT))) continue;
                                                    Move seq[5] = {Move(d_from, d), Move(q0, q1), m2, Move(q1, YU), Move(XU, YU)};
                                                    Position cur = p0; bool good = true;
                                                    for (int k = 0; k < 5; k++) {
                                                        if (!cur.is_legal(seq[k])) { good = false; break; }
                                                        cur = cur.push(seq[k]);
                                                    }
                                                    if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                                        {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31");
} {
    string dt = (p0.turn == WHITE) ? (string(1,'0'+J.tu)+char('0'+J.tl)) : (string(1,'0'+J.tl)+char('0'+J.tu));
    sa63_check_p31_pos((p0.turn == WHITE) ? p0 : p0.mirror(), dt, "3e_d2_p31_2ply");
} gs.d2_p31++; ok2 = true; break;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            if (!ok2) {
                                all_d2_ok = false;
                                if (gs.fail_lines.size() < 20) {
                                    ostringstream os;
                                    os << "D2_3E_FAIL " << J.name << " t=" << J.t << " m=" << J.mode << " d=" << d
                                       << " raw=" << f.raw << " mv=" << mv.to_uci() << " m2=" << m2.to_uci()
                                       << " fen=" << nxt2.fen();
                                    gs.fail_lines.push_back(os.str());
                                }
                            }
                        }
                        if (all_d2_ok) closed = true;
                    }
                    if (!closed) {
                        gs.fail++;
                        if (gs.fail_lines.size() < 20) {
                            ostringstream os;
                            os << "POSTD_3E_FAIL " << J.name << " t=" << J.t << " m=" << J.mode << " d=" << d
                               << " raw=" << f.raw << " mv=" << mv.to_uci() << " fen=" << nxt.fen();
                            gs.fail_lines.push_back(os.str());
                        }
                    }
                }
            }
        }
    }
    return gs;
}

int main() {
    init_all();
    struct Cap { string nm; int X, Y; };
    vector<Cap> U_caps = {{"a7b6", 48, 41}, {"h7g6", 55, 46}, {"f7e6", 53, 44}, {"f7g6", 53, 46}};
    vector<Cap> L_caps = {{"a2b3",  8, 17}, {"h2g3", 15, 22}, {"f2e3", 13, 20}, {"f2g3", 13, 22}};

    vector<Job3e> imm_jobs, unlock_jobs, postd_jobs;
    int pair_tag_cnt = 0;

    for (const auto& cu : U_caps) {
        for (const auto& cl : L_caps) {
            string nm = cu.nm + "_" + cl.nm;
            for (int tu : {0, 1, 2}) {
                for (int tl : {0, 1, 2}) {
                    int t = tu * 10 + tl;
                    if (t == 0) continue;
                    // Phase 0: C1 = C_U (home-excluded => f7 needs tu!=0), C2 = C_L (unexcluded!)
                    if (!(cu.X == 53 && tu == 0)) {
                        bool cl_unexcl = (cl.X == 8 && tl != 1) || (cl.X == 15 && tl != 2) || (cl.X == 13 && tl == 0);
                        if (cl_unexcl) imm_jobs.push_back({nm, t, tu, tl, cu.X, cu.Y, cl.X, cl.Y, 0, 0});
                    }
                    // Surviving simultaneously-excluded (C_U, C_L, t):
                    if (cu.X == 53 && tu == 0) continue;
                    if (cl.X == 13 && tl == 0) continue;
                    pair_tag_cnt++;
                    // Phase 1: Pre-D Nh8-f7 unlock (when C_U == h7g6 and tu == 1; J-dual covers Nh1-f2!)
                    if (cu.X == 55 && tu == 1) {
                        unlock_jobs.push_back({nm, t, tu, tl, cu.X, cu.Y, cl.X, cl.Y, 1, 53});
                    }
                    // Phase 2: Displaced pushes YU->YU-8 (mode 3) and YL->YL+8 (mode 4)
                    postd_jobs.push_back({nm, t, tu, tl, cu.X, cu.Y, cl.X, cl.Y, 3, cu.Y - 8});
                    postd_jobs.push_back({nm, t, tu, tl, cu.X, cu.Y, cl.X, cl.Y, 4, cl.Y + 8});
                    // Phase 2: Standard ordinary pushes D (mode 2)
                    int tag[2] = {tu, tl};
                    for (int d = 16; d < 48; d++) {
                        int l = (d < 32);
                        int s = (l ? 8 : 48) + d % 8;
                        if (!l && (s == cu.X || s == cu.Y + 8)) continue;
                        if ( l && (s == cl.X || s == cl.Y - 8)) continue;
                        if (abs(s - d) == 8 && (s%8==0 || s%8==7 || (s%8==5 && tag[l]!=0))) continue;
                        if (d == cu.Y || d == cl.Y) continue;
                        if (abs(s - d) == 16 && ((s+d)/2 == cu.Y || (s+d)/2 == cl.Y)) continue;
                        postd_jobs.push_back({nm, t, tu, tl, cu.X, cu.Y, cl.X, cl.Y, 2, d});
                    }
                }
            }
        }
    }
    assert(pair_tag_cnt == 96);
    cout << "Built " << imm_jobs.size() << " Phase-0 Imm-at-C2 jobs + " << unlock_jobs.size()
         << " Phase-1 Nh8-f7 Unlock jobs + " << pair_tag_cnt << " pair-tags ("
         << postd_jobs.size() << " Phase-2 post-D jobs).\n" << flush;

    omp_set_num_threads(4);

    vector<Out3e> i_outs(imm_jobs.size());
    #pragma omp parallel for schedule(dynamic, 2)
    for (int i = 0; i < (int)imm_jobs.size(); i++) i_outs[i] = run_imm_c2_3e(imm_jobs[i]);
    long long itar = 0, imiss = 0, ifail = 0;
    for (const auto& o : i_outs) { itar += o.targets; imiss += o.misses_d0; ifail += o.fail; }
    cout << "Phase 0 (Pre-D Imm-at-C2 Unexcluded, " << imm_jobs.size() << " jobs): targets=" << itar
         << " d0_miss=" << imiss << " FAIL=" << ifail << "\n" << flush;
    int sh = 0;
    for (const auto& o : i_outs) for (const auto& l : o.fail_lines) if (sh++ < 25) cout << "  " << l << "\n";

    vector<Out3e> u_outs(unlock_jobs.size());
    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < (int)unlock_jobs.size(); i++) u_outs[i] = run_unlock_3e(unlock_jobs[i]);
    long long utar = 0, umiss = 0, ufail = 0;
    for (const auto& o : u_outs) { utar += o.targets; umiss += o.misses_d0; ufail += o.fail; }
    cout << "Phase 1 (Pre-D Nh8-f7 Unlock both colors, " << unlock_jobs.size() << " jobs): targets=" << utar
         << " d0_miss=" << umiss << " FAIL=" << ufail << "\n" << flush;
    sh = 0;
    for (const auto& o : u_outs) for (const auto& l : o.fail_lines) if (sh++ < 25) cout << "  " << l << "\n";

    vector<Out3e> p_outs(postd_jobs.size());
    #pragma omp parallel for schedule(dynamic, 8)
    for (int i = 0; i < (int)postd_jobs.size(); i++) p_outs[i] = run_postd_3e(postd_jobs[i]);
    long long ptar = 0, pmiss = 0, pcap = 0, plose = 0, pchk = 0, pbfs = 0, pw4 = 0, pp31 = 0, pfail = 0;
    long long pd2p = 0, pd2c = 0, pd2l = 0, pd2k = 0, pd2p31 = 0;
    for (const auto& o : p_outs) {
        ptar += o.targets; pmiss += o.misses_d0; pcap += o.d1_cap; plose += o.d1_lose;
        pchk += o.d1_chk; pbfs += o.d1_bfs; pw4 += o.d1_w4_3ply; pp31 += o.d1_p31; pfail += o.fail;
        pd2p += o.d2_parents; pd2c += o.d2_cap; pd2l += o.d2_lose; pd2k += o.d2_chk; pd2p31 += o.d2_p31;
    }

    cout << "========================================================\n";
    cout << "COMPLETE III-preD `3e_dbl_home_UL` Results (ALL 16 pairs, 96 pair-tags, " << postd_jobs.size() << " post-D jobs):\n";
    cout << "  preD_immC2_tar  = " << itar << " (d0_miss=" << imiss << " FAIL=" << ifail << ")\n";
    cout << "  preD_unlock_tar = " << utar << " (d0_miss=" << umiss << " FAIL=" << ufail << ")\n";
    cout << "  postD_targets   = " << ptar << "\n";
    cout << "  d0_misses       = " << pmiss << "\n";
    cout << "  d1_cap          = " << pcap << "\n";
    cout << "  d1_lose_tag     = " << plose << "\n";
    cout << "  d1_chk_forced   = " << pchk << "\n";
    cout << "  d1_bfs          = " << pbfs << "\n";
    cout << "  d1_w4_3ply      = " << pw4 << "\n";
    cout << "  d1_p31          = " << pp31 << "\n";
    cout << "  d2_parents      = " << pd2p << " (cap=" << pd2c << " lose=" << pd2l << " chk=" << pd2k
         << " p31=" << pd2p31 << ")\n";
    cout << "  POSTD_FAILS     = " << pfail << "\n";
    cout << "  TOTAL_FAILS     = " << (ifail + ufail + pfail) << "\n";
    cout << "========================================================\n";
    sh = 0;
    for (const auto& o : p_outs) for (const auto& l : o.fail_lines) if (sh++ < 40) cout << "  " << l << "\n";
    cout << "SA63_AUDIT_3E: castling=" << SA63_CASTLING_SEEN << " w4_q=" << SA63_W4_QUERIES
         << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN << " w4_bad_raw=" << SA63_W4_BAD_RAW
         << " p31_q=" << SA63_P31_QUERIES << " p31_bad_fam=" << SA63_P31_BAD_FAM
         << " p31_bad_frame=" << SA63_P31_BAD_FRAME << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return (ifail + ufail + pfail) == 0 ? 0 : 1;
}
