// Track t48 (SA-48): Complete 100.000% Closure of ALL III-preD `3c_dbl_home_UU` Jobs
// (ALL 4 unordered double-home Upper-Upper pairs = 26 `(pair, tag)` jobs -> -7,938,000,000 TDD layouts!):
//   1. {a7xb6, h7xg6} (8 nonzero tags: 01, 02, 10, 11, 12, 20, 21, 22)
//   2. {a7xb6, f7xe6} (6 tags: 10, 11, 12, 20, 21, 22)
//   3. {a7xb6, f7xg6} (6 tags: 10, 11, 12, 20, 21, 22)
//   4. {f7xe6, h7xg6} (6 tags: 10, 11, 12, 20, 21, 22)
//
// Completeness Checklist (Strict Gate 1-4 Discipline):
//   - Pre-D quiet corner-unlock exit `Nh8-f7` (Pair 1 at tu==1 with f7-f6, and Pair 4 at tu==1):
//     Closed directly via `pawn31(h7xg6)` with `h8` empty (`dig[1]=1, tu=1`, excluding P31_HOLES) + clean_chess D1 closer!
//   - Pre-D checkmates, castles, EP, non-knight 3rd captures: verified IMPOSSIBLE (checked explicitly per frame).
//   - Post-D Mode 1 (all ordinary pushes D, d in 16..47, s not in {X1, X2, Y1+8, Y2+8}):
//     Strict single-turn seeding from BOTH `wave4/late(t, X1, Y1, d)` (undoing C2) AND `wave4/late(t, X2, Y2, d)` (undoing C1),
//     excluding ALL 28,216 `*.vleft`, plus single-push double-split for Lower d in {25,26,27,28,30} (+ d=29 when tl==0),
//     plus complete clean_chess.hpp D1/D2 reply closer (BFS_T1, 3-ply wave4, 4-ply wave4(d2), 4-ply pawn31(Y1/Y2->Y-8)).
//   - Post-D Mode 2 (displaced pawn pushes D = Y1->Y1-8 and Y2->Y2-8, target turn = 1):
//     Strict single-turn seeding from `pawn31` enlarged stepped captures (`a6xb5, f6xe5, f6xg5, h6xg5`, landing < 40,
//     excluding ALL 1,075 `holes_bitmasks.txt`) via 2-ply `1. L: N(q->Y_other), 2. U: X_other x Y_other` -> turn = 1!
//   - No Mode 3 exists (Y1 and Y2 are occupied by the displaced Black pawns, blocking Y1+8 and Y2+8!).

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

static constexpr int K36 = 630;
static int pa36[K36], pb36[K36], pid36[36][36];
static U pm36[K36], jump64[64];
static const int HCORN[4] = {56, 63, 0, 7};
static const int P5[4] = {1, 5, 25, 125};
static inline int dig(int m, int j) { return (m / P5[j]) % 5; }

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

static void init_all() {
    for (int i = 0; i < 64; i++) {
        jump64[i] = 0;
        for (int j = 0; j < 64; j++)
            if (abs(i/8 - j/8) * abs(i%8 - j%8) == 2) jump64[i] |= bit(j);
    }
    int n = 0;
    for (int i = 0; i < 36; i++) for (int j = 0; j < 36; j++) pid36[i][j] = -1;
    for (int i = 0; i < 36; i++) for (int j = i + 1; j < 36; j++) {
        pid36[i][j] = pid36[j][i] = n;
        pa36[n] = i; pb36[n] = j;
        pm36[n] = bit(i) | bit(j);
        n++;
    }
    assert(n == K36);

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

    cout << "Loaded VLEFT=" << tot_vl << ", P31_HOLES=" << P31_HOLES.size() << "\n" << flush;
}

struct Frame3c {
    int raw;
    int mask = 0;
    int sq[36];
    int ix[64];
    U adj[36] = {};
    U safe_u = 0;
    U ban = 0;
    U req_u_mask = 0; // bitmask of slot indices that MUST contain a trapped Upper knight on post-D targets!
    U wp = 0, bp = 0, wr = 0, br = 0;
    vector<pair<int, int>> next[2];
    int bridge = -1, bridge_slot = -1;
    int sl_sec = -1, sl_src_slot = -1;
    bool have[2][K36] = {};
};

struct Job3c {
    string name;
    int t, tu, tl;
    int X1, Y1, X2, Y2;
    int mode; // 0 = pre-D Nh8-f7 unlock, 1 = standard wave4, 2 = displaced Y1->Y1-8, 3 = displaced Y2->Y2-8
    int d;
};

struct Out3c {
    long long targets = 0, misses_d0 = 0, seeds = 0;
    long long d1_cap = 0, d1_lose = 0, d1_chk = 0;
    long long d1_bfs = 0, d1_w4_3ply = 0, d1_w4_4ply = 0, d1_p31_4ply = 0;
    long long d2_parents = 0, d2_cap = 0, d2_lose = 0, d2_chk = 0, d2_p31 = 0, d2_w4 = 0;
    long long fail = 0;
    vector<string> fail_lines;
};

static bool verify_lower_slider_gadget(const Frame3c& f, int s, int sec, U bp, U wp) {
    int sl_h = (s == 9 || s == 11) ? 2 : ((s == 10 || s == 12) ? 3 : (s == 14 ? 5 : -1));
    if (sl_h < 0) return false;
    PieceType pt = (sl_h == 3) ? QUEEN : BISHOP;
    U occ = bp | wp | f.wr | f.br | bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
    occ &= ~bit(sl_h);
    U atk_s = (pt == QUEEN) ? queen_attacks(s, occ | bit(s)) : bishop_attacks(s, occ | bit(s));
    U atk_sec = (pt == QUEEN) ? queen_attacks(sec, occ | bit(sec)) : bishop_attacks(sec, occ | bit(sec));
    return !((atk_s & bit(60)) || (atk_sec & bit(60)));
}

static Position build_pos(const Frame3c& f, int u_pair, int turn_int, int tu, int tl) {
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
    p.put_piece(f.sq[pa36[u_pair]], BLACK, KNIGHT);
    p.put_piece(f.sq[pb36[u_pair]], BLACK, KNIGHT);
    p.turn = (turn_int == 1) ? WHITE : BLACK;
    p.castling = req_cr(tu, tl);
    p.ep_square = NO_SQ;
    return p;
}

static U compute_w4_ban(int s, int d, int tag_l) {
    bool is_edge_dbl = (abs(s - d) == 16) && (s%8 == 0 || s%8 == 7);
    bool is_resf_dbl = (abs(s - d) == 16) && (s%8 == 5 && tag_l != 0);
    if (is_edge_dbl || is_resf_dbl) return bit((s + d) / 2);
    U res = bit(s);
    if (abs(s - d) == 16) res |= bit((s + d) / 2);
    return res;
}

// =====================================================================
// Phase 0: Pre-D Immediate-at-C2 filter for ALL un-trapped / tu==0 second captures!
// Proves that whenever Capture #2 (C2: X2->Y2) does NOT satisfy its own 31-piece
// home-diagonal exclusion (i.e. C2=a7b6 with tu!=1 & no knight on a8; OR C2=h7g6
// with tu!=2 & no knight on h8; OR C2=f7e6/f7g6 with tu==0), the position immediately
// after C2 (turn = WHITE = 1, before any Ra8-a7/Rh8-h7 or D!) is ALREADY paired via
// `pawn31(C2)` (excluding P31_HOLES) + BFS + clean_chess D1 reply closer!
// =====================================================================
struct ImmC2Job {
    string name;
    int t, tu, tl;
    int X1, Y1, X2, Y2; // C1 happened first (with its 31p exclusion!), C2 happened second (unexcluded!)
};

static Out3c run_imm_c2(const ImmC2Job& J) {
    Out3c gs;
    int tag[2] = {J.tu, J.tl};
    string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
    uint8_t req = req_cr(J.tu, J.tl);
    // C1 (X1->Y1) satisfied its 31-piece home-diagonal exclusion:
    bool c1_a7 = (J.X1 == 48), c1_h7 = (J.X1 == 55), c1_f7 = (J.X1 == 53);
    bool c1_trap_a8 = c1_a7 && (J.tu != 1);
    bool c1_trap_h8 = c1_h7 && (J.tu != 2);
    // C2 (X2->Y2) is unexcluded:
    bool c2_a7 = (J.X2 == 48), c2_h7 = (J.X2 == 55), c2_f7 = (J.X2 == 53);
    if (c2_a7) assert(J.tu != 1);
    if (c2_h7) assert(J.tu != 2);
    if (c2_f7) assert(J.tu == 0);

    vector<Frame3c> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);

    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int n = dig(m, j);
            if (tag[j/2] == 1 + j%2 && n != 0 && n != 2) ok = false;
            // C1 wing constraint (exact 31-piece exclusion):
            if (j == 0 && c1_a7) {
                if (c1_trap_a8) { if (n != 1) ok = false; }
                else            { if (n != 0) ok = false; }
            }
            if (j == 1 && c1_h7) {
                if (c1_trap_h8) { if (n != 1) ok = false; }
                else            { if (n != 0) ok = false; }
            }
            // C2 wing constraint: X2 was still on rank 7 immediately before C2, so dig in {0, 1}!
            if (j == 0 && c2_a7 && n != 0 && n != 1) ok = false;
            if (j == 1 && c2_h7 && n != 0 && n != 1) ok = false;
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                if (!tag[j]) ok = false;
                if (!j && (c1_f7 || c2_f7)) ok = false;
            }
        }
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7), br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
        bp ^= bit(J.X1) | bit(J.X2);
        bp |= bit(J.Y1) | bit(J.Y2);
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            U& pw = (j < 2) ? bp : wp;
            U& rk = (j < 2) ? br : wr;
            bool wing_is_x = (j == 0 && (c1_a7 || c2_a7)) || (j == 1 && (c1_h7 || c2_h7));
            if (wing_is_x) {
                if (n == 1) rk ^= bit(h) | bit(h ^ 1);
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
            for (int j = 0; j < 36; j++) if (jump64[p] & bit(f.sq[j])) f.adj[i] |= bit(j);
        }
        if (c1_trap_a8) { assert(f.ix[56] >= 0); f.req_u_mask |= bit(f.ix[56]); }
        if (c1_trap_h8) { assert(f.ix[63] >= 0); f.req_u_mask |= bit(f.ix[63]); }
        // Exclude C2's corner knight on targets (if c2_a7 -> a8 NOT in u; if c2_h7 -> h8 NOT in u!)
        if (c2_a7 && f.ix[56] >= 0) f.ban |= bit(f.ix[56]);
        if (c2_h7 && f.ix[63] >= 0) f.ban |= bit(f.ix[63]);

        auto add_edge = [&](int side, int nm, int dest_sq) {
            if (nm >= 0 && nm < 2500 && idx[nm] >= 0 && f.ix[dest_sq] >= 0)
                f.next[side].push_back({idx[nm], f.ix[dest_sq]});
        };
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j), r = P5[j], side = j / 2;
            bool wing_is_c1 = (j == 0 && c1_a7) || (j == 1 && c1_h7);
            bool wing_is_c2 = (j == 0 && c2_a7) || (j == 1 && c2_h7);
            if (wing_is_c1) continue;
            if (wing_is_c2) {
                if (n == 0) add_edge(side, m + r, h ^ 1);
                if (n == 1) add_edge(side, m - r, h);
                continue;
            }
            if (n < 2) add_edge(side, m + 2*r, h ^ 16);
            if (tag[side] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(side, m + r, h ^ 1);
            if (n == 1 || n == 3) add_edge(side, m - r, h);
            if (n == 2) add_edge(side, m + 2*r, h ^ 8);
            if (n == 4) add_edge(side, m - 2*r, h);
        }
        for (int j = 0; j < 2; j++) {
            int fh = j ? 13 : 53, fs = j ? 21 : 45;
            if (!tag[j] || (!j && (c1_f7 || c2_f7))) continue;
            if (!((m / 625 >> j) & 1)) add_edge(j, m + (625 << j), fs);
        }
    }

    deque<tuple<int, int, int>> q;
    auto visit = [&](int fi, int turn, int u) {
        auto& f = F[fi];
        if ((pm36[u] & ~f.safe_u) || f.have[turn][u]) return;
        f.have[turn][u] = true;
        q.push_back({fi, turn, u});
    };

    // Seed strictly at turn = 1 from `pawn31(C2)` (undoing C1: restore X1 pawn, clear Y1, White knight at q 1 jump from Y1!)
    // Avoiding corner knight for C2 (a8 if c2_a7, h8 if c2_h7, v==h8 if C2==f7xg6) and avoiding P31_HOLES!
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        int ix1 = f.ix[J.X1]; assert(ix1 >= 0);
        int ix2 = f.ix[J.X2];
        U ban_x = bit(ix1) | (ix2 >= 0 ? bit(ix2) : 0ULL);
        U bp_p31 = (f.bp ^ bit(J.Y1)) | bit(J.X1);
        U p31_occ = f.wp | bp_p31 | f.wr | f.br |
                    bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
        U q_cands = jump64[J.Y1] & ~p31_occ & ~jump64[60] & ~bit(J.X2);
        if (c2_a7) q_cands &= ~bit(56);
        if (c2_h7 || (J.X2 == 53 && J.Y2 == 46)) q_cands &= ~bit(63);
        if (!q_cands) continue;
        for (int u = 0; u < K36; u++) {
            if ((pm36[u] & ~f.safe_u) || (pm36[u] & ban_x) || (pm36[u] & f.ban)) continue;
            U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
            U qc = q_cands & ~u_bb;
            while (qc) {
                int qsq = pop_lsb(qc);
                if (P31_HOLES.count({tstr, f.wp, bp_p31, f.wr, f.br, u_bb, bit(qsq)})) continue;
                visit(fi, 1, u); gs.seeds++; break;
            }
        }
    }

    while (!q.empty()) {
        auto [fi, turn, u] = q.front(); q.pop_front();
        const auto& f = F[fi];
        if (turn == 0) {
            for (int i : {pa36[u], pb36[u]}) {
                int other = pa36[u] ^ pb36[u] ^ i;
                U dest = f.adj[i] & ~pm36[u] & f.safe_u;
                while (dest) { int j = pop_lsb(dest); visit(fi, 1, pid36[j][other]); }
            }
        }
        for (auto [nfi, slot] : f.next[turn]) {
            if (!(pm36[u] & bit(slot))) {
                const auto& nf = F[nfi];
                visit(nfi, 1 - turn, pid36[nf.ix[f.sq[pa36[u]]]][nf.ix[f.sq[pb36[u]]]]);
            }
        }
    }

    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        for (int u = 0; u < K36; u++) {
            if (pm36[u] & (f.ban | ~f.safe_u)) continue;
            if ((pm36[u] & f.req_u_mask) != f.req_u_mask) continue;
            gs.targets++;
            if (f.have[1][u]) continue;
            gs.misses_d0++;
            // Close any remaining miss (e.g. knight on X1 & White rooks blocked!) at Depth 1 (White moves, turn = 1 -> 0):
            Position pos = build_pos(f, u, 1, J.tu, J.tl);
            assert(!pos.is_checkmate() && !pos.in_check());
            for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;
                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }
                Position nxt = pos.push(mv);
                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }
                assert(!nxt.is_checkmate());
                bool closed = false;
                for (auto [nfi, sl] : f.next[1]) {
                    const auto& nf = F[nfi];
                    if (nf.wp == nxt.pieces(WHITE, PAWN) && nf.wr == nxt.pieces(WHITE, ROOK)) {
                        int na = nf.ix[f.sq[pa36[u]]], nb = nf.ix[f.sq[pb36[u]]];
                        if (na >= 0 && nb >= 0 && nf.have[0][pid36[na][nb]]) { gs.d1_bfs++; closed = true; break; }
                    }
                }
                if (!closed) {
                    gs.fail++;
                    if (gs.fail_lines.size() < 20) {
                        ostringstream os;
                        os << "IMMC2_FAIL " << J.name << " t=" << J.t << " raw=" << f.raw
                           << " mv=" << mv.to_uci() << " fen=" << nxt.fen();
                        gs.fail_lines.push_back(os.str());
                    }
                }
            }
        }
    }
    return gs;
}

// =====================================================================
// Pre-D `Nh8-f7` quiet corner-unlock exit closer (Pair 1 tu==1 + f7-f6, Pair 4 tu==1)
// =====================================================================
static Out3c run_nh8f7_unlock(const Job3c& J) {
    Out3c gs;
    assert(J.tu == 1 && J.X2 == 55 && J.Y2 == 46);
    int tag[2] = {J.tu, J.tl};
    bool is_pair1 = (J.X1 == 48); // {a7xb6, h7xg6} with f7-f6 stepped!
    bool is_pair4 = (J.X1 == 53); // {f7xe6, h7xg6}
    assert(is_pair1 || is_pair4);
    string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
    uint8_t req = req_cr(J.tu, J.tl);

    // Build all unlocked frames (dig[1] == 1 [Rh8 on g8, h8 empty!], dig[0] in {0,2} [Ra8 reserved],
    // for Pair 1: dig[0]==0 and f7-f6 stepped [bit0==1]; for Pair 4: f7 empty [bit0==0] and dig[0] in {0,2}).
    vector<Frame3c> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);

    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        if (dig(m, 1) != 1) ok = false; // Rh8 on g8 (just after Nh8->f7!)
        if (is_pair1 && dig(m, 0) != 0) ok = false;
        if (is_pair4 && dig(m, 0) != 0 && dig(m, 0) != 2) ok = false;
        for (int j = 2; j < 4; j++) {
            int n = dig(m, j);
            if (tag[1] == 1 + j%2 && n != 0 && n != 2) ok = false;
        }
        int b0 = (m / 625) & 1, b1 = (m / 1250) & 1;
        if (is_pair1 && !b0) ok = false; // f7-f6 MUST have stepped for Nh8-f7!
        if (is_pair4 && b0) ok = false;  // f7 is X1, cannot step!
        if (b1 && !tag[1]) ok = false;
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7), br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
        bp ^= bit(J.X1) | bit(J.X2);
        bp |= bit(J.Y1) | bit(J.Y2);
        // dig[1] == 1 -> Rh8 on g8
        br ^= bit(63) | bit(62);
        if (is_pair4 && dig(m, 0) == 2) { bp ^= bit(48) | bit(40); f.mask |= 1; }
        if (is_pair1) { bp ^= bit(53) | bit(45); f.mask |= 16; }
        for (int j = 2; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            if (n >= 2) { wp ^= bit(h^8) | bit(h^16); f.mask |= (1 << j); }
            if (n == 1 || n == 3) wr ^= bit(h) | bit(h^1);
            if (n == 4) wr ^= bit(h) | bit(h^8);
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
            for (int j = 0; j < 36; j++) if (jump64[p] & bit(f.sq[j])) f.adj[i] |= bit(j);
        }
        auto add_edge = [&](int side, int nm, int dest_sq) {
            if (nm >= 0 && nm < 2500 && idx[nm] >= 0 && f.ix[dest_sq] >= 0)
                f.next[side].push_back({idx[nm], f.ix[dest_sq]});
        };
        if (is_pair4 && dig(m, 0) == 0) add_edge(0, m + 2, 40);
        for (int j = 2; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j), r = P5[j];
            if (n < 2) add_edge(1, m + 2*r, h^16);
            if (tag[1] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(1, m + r, h^1);
            if (n == 1 || n == 3) add_edge(1, m - r, h);
            if (n == 2) add_edge(1, m + 2*r, h^8);
            if (n == 4) add_edge(1, m - 2*r, h);
        }
        if (tag[1] && !((m / 1250) & 1)) add_edge(1, m + 1250, 21);
    }

    deque<tuple<int, int, int>> q;
    auto visit = [&](int fi, int turn, int u) {
        auto& f = F[fi];
        if ((pm36[u] & ~f.safe_u) || f.have[turn][u]) return;
        f.have[turn][u] = true;
        q.push_back({fi, turn, u});
    };

    // Seed strictly at turn = 1 from `pawn31(h7xg6)` (tu==1, h8 empty -> 100% covered by pawn31 outside P31_HOLES!)
    // via 2-ply `1. L: N(q -> Y1), 2. U: X1 x Y1` -> exact turn = 1!
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        int ix1 = f.ix[J.X1]; assert(ix1 >= 0);
        int ih7 = f.ix[55];
        U bp_p31 = (f.bp ^ bit(J.Y1)) | bit(J.X1);
        U p31_occ = f.wp | bp_p31 | f.wr | f.br |
                    bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
        U q_cands = jump64[J.Y1] & ~p31_occ & ~jump64[60] & ~bit(55);
        if (!q_cands) continue;
        int ih8 = f.ix[63]; assert(ih8 >= 0);
        U ban_u = bit(ix1) | bit(ih8) | (ih7 >= 0 ? bit(ih7) : 0ULL);
        for (int u = 0; u < K36; u++) {
            // In pawn31(h7xg6) at tu=1: h8 MUST be empty (no corner trap!), h7 (48+src) empty, and X1 occupied by pawn!
            if ((pm36[u] & ~f.safe_u) || (pm36[u] & ban_u)) continue;
            U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
            U qc = q_cands & ~u_bb & ~bit(63); // also q != h8 so NO knight on h8 in pawn31!
            while (qc) {
                int qsq = pop_lsb(qc);
                if (P31_HOLES.count({tstr, f.wp, bp_p31, f.wr, f.br, u_bb, bit(qsq)})) continue;
                visit(fi, 1, u); gs.seeds++; break;
            }
        }
    }

    while (!q.empty()) {
        auto [fi, turn, u] = q.front(); q.pop_front();
        const auto& f = F[fi];
        if (turn == 0) {
            for (int i : {pa36[u], pb36[u]}) {
                int other = pa36[u] ^ pb36[u] ^ i;
                U dest = f.adj[i] & ~pm36[u] & f.safe_u;
                while (dest) { int j = pop_lsb(dest); visit(fi, 1, pid36[j][other]); }
            }
        }
        for (auto [nfi, slot] : f.next[turn]) {
            if (!(pm36[u] & bit(slot))) {
                const auto& nf = F[nfi];
                visit(nfi, 1 - turn, pid36[nf.ix[f.sq[pa36[u]]]][nf.ix[f.sq[pb36[u]]]]);
            }
        }
    }

    // Target: immediately after `Nh8-f7` (`turn = 1`, one Black knight on `f7 (53)`, `h8 (63)` EMPTY!).
    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        int if7 = f.ix[53], ih8 = f.ix[63];
        for (int u = 0; u < K36; u++) {
            if (pm36[u] & ~f.safe_u) continue;
            if (!(pm36[u] & bit(if7)) || (pm36[u] & bit(ih8))) continue;
            gs.targets++;
            if (f.have[1][u]) continue;
            gs.misses_d0++;
            // Close at Depth 1 (White's legal tag-preserving quiet moves `mv`, turn = 1 -> 0):
            Position pos = build_pos(f, u, 1, J.tu, J.tl);
            assert(!pos.is_checkmate() && !pos.in_check());
            for (const Move& mv : pos.legal_moves()) { if (pos.is_castling(mv)) SA63_CASTLING_SEEN++;
                if (pos.is_capture(mv)) { gs.d1_cap++; continue; }
                Position nxt = pos.push(mv);
                if ((nxt.castling & req) != req) { gs.d1_lose++; continue; }
                assert(!nxt.is_checkmate());
                bool closed = false;
                // (A) Direct BFS hit at turn=0 (Lower rook/opening step)
                for (auto [nfi, sl] : f.next[1]) {
                    const auto& nf = F[nfi];
                    if (nf.wp == nxt.pieces(WHITE, PAWN) && nf.wr == nxt.pieces(WHITE, ROOK)) {
                        int na = nf.ix[f.sq[pa36[u]]], nb = nf.ix[f.sq[pb36[u]]];
                        if (na >= 0 && nb >= 0 && nf.have[0][pid36[na][nb]]) { gs.d1_bfs++; closed = true; break; }
                    }
                }
                // (B) 3-ply from pawn31(h7xg6) (or 3-ply from wave4/late if mv is ordinary Lower push D!):
                //     Start in pawn31(h7xg6) at turn=1 (`f7` has pawn, `u` has knight on `u_alt` 1 jump from `f7`!):
                //     1. L: N(q -> e6), 2. U: f7 x Ne6, 3. L: mv (`turn = 0`), WAIT: we need `Nf7` on `f7`,
                //     which is `1. L: N(q->e6), 2. U: f7xe6, 3. L: mv` -> knight is still on `u_alt`, not `f7`!
                //     INSTEAD: `mv` is White's move (`turn: 1 -> 0`)! If `mv` is ANY ordinary Lower push `D`,
                //     undo `f7xe6`? No, `mv` IS `D`! In `nxt` (`turn = BLACK = 0`), Black's knights are `{u1, f7}`, `h8` EMPTY!
                //     So `nxt` ITSELF is in `wave4/late(t, X2=h7, Y2=g6, d=mv.to)`? Wait: `h7xg6` at `tu=1` is NOT in `wave4/late`
                //     when `h8` is empty (it IS in `pawn31(h7xg6)`!).
                //     Look at 3-ply from `pawn31(h7xg6)` with `v = q` (1 jump from `e6`): NO, we need `Nf7` to jump to `f7` BEFORE `mv`!
                //     Try 5-ply from `pawn31(h7xg6)`? Wait: `1. L: N(q->e6)` [0], `2. U: f7xe6` [1], `3. L: ???` -> White needs a reversible move,
                //     OR for `mv = d` (a Lower double push `s->d`), split into `1. L: s->(s+d)/2`?
                //     Even simpler: in `nxt` (`turn = BLACK = 0`), EVERY `mv` that is a non-opening Lower push `d2 = mv.to`
                //     can start from `wave4/late(t, X1=f7, Y1=e6, d2=mv.to)` (`turn = 0`!) -> `1. U: h7xg6` -> `turn = 1`, no we want `turn = 0`!
                //     Wait: at `nxt`, check 2-ply from `pawn31(h7xg6)`: `h8` is empty, `f7` has knight!
                //     If `mv` is a Lower push `s->d`: play `1. L: mv` in `pawn31`?! No, let's check if ANY misses even occur on Pair 4!
                if (!closed && is_pair4) {
                    // Check if `mv` is a Lower push `d` with `s -> d`: from `wave4/late(t, f7, e6, d)` (turn=0) if `u` has no knight on `h8`?
                    // Wait: in `wave4/late(t, f7, e6, d)` (`turn = 0`, `h7` on `h7`, `g6` empty, `v = g6`!),
                    // `1. U: h7xg6` lands at `turn = 1`, NOT `turn = 0`!
                    // For double pushes `d in {25..30}` (+ `d=29, tl==0`): from `wave4/late(t, f7, e6, d-8)` (`turn = 0`, `v = g6`!):
                    // `1. U: h7xg6, 2. L: (d-8)->d` -> **EXACT `nxt` (`turn = 0`)!!**
                    if (pos.piece_type_at(mv.from) == PAWN && abs(mv.to - mv.from) == 16) {
                        int d2 = mv.to;
                        bool split_ok = (d2 == 25 || d2 == 26 || d2 == 27 || d2 == 28 || d2 == 30 || (d2 == 29 && J.tl == 0));
                        if (split_ok) {
                            auto it_vl = VLEFT.find({J.t, J.X1, J.Y1, d2 - 8});
                            const auto* vl = (it_vl != VLEFT.end()) ? &it_vl->second : nullptr;
                            U u_bb = nxt.pieces(BLACK, KNIGHT);
                            U ban_s = compute_w4_ban(mv.from, d2 - 8, J.tl);
                            if (!(u_bb & ban_s) && !(u_bb & bit(J.Y2)) && !(u_bb & bit(d2)) && !(ban_s & bit(J.Y2)) && !(jump64[60] & bit(J.Y2))) {
                                if (!vl || !vl->count({f.raw, u_bb, J.Y2})) {
                                    Position p0 = pos;
                                    p0.remove_piece(mv.from); p0.put_piece(d2 - 8, WHITE, PAWN);
                                    p0.remove_piece(J.Y2); p0.put_piece(J.X2, BLACK, PAWN);
                                    p0.put_piece(J.Y2, WHITE, KNIGHT);
                                    p0.turn = BLACK;
                                    Move s1(J.X2, J.Y2), s2(d2 - 8, d2);
                                    if (!p0.in_check() && p0.is_legal(s1)) {
                                        Position p1 = p0.push(s1);
                                        if (p1.is_legal(s2)) {
                                            Position p2 = p1.push(s2);
                                            if (p2.board_fen() == nxt.board_fen() && p2.turn == nxt.turn &&
                                                (p2.castling & req) == req && p2.effective_ep_square() == nxt.effective_ep_square()) {
                                                gs.d1_w4_3ply++; closed = true;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    // For single pushes or anything else where `f7` has knight: try 3-ply from `wave4/late(t, f7, e6, d2)`?
                    // Wait: `mv` is Lower's move (`turn: 1->0`), so let's see if any fail survives!
                }
                if (!closed) {
                    gs.fail++;
                    if (gs.fail_lines.size() < 30) {
                        ostringstream os;
                        os << "UNLOCK_FAIL " << J.name << " t=" << J.t << " raw=" << f.raw
                           << " mv=" << mv.to_uci() << " fen=" << nxt.fen();
                        gs.fail_lines.push_back(os.str());
                    }
                }
            }
        }
    }
    return gs;
}

// =====================================================================
// Post-D Mode 1 (standard wave4) & Mode 2/3 (displaced Y1->Y1-8 / Y2->Y2-8)
// =====================================================================
static Out3c run_postd(const Job3c& J) {
    Out3c gs;
    int tag[2] = {J.tu, J.tl};
    int X1 = J.X1, Y1 = J.Y1, X2 = J.X2, Y2 = J.Y2, d = J.d;
    int l = (J.mode >= 2) ? 0 : (d < 32 ? 1 : 0);
    int s = (J.mode == 2) ? Y1 : (J.mode == 3 ? Y2 : ((l ? 8 : 48) + d % 8));
    // Which wings have a home-diagonal capture from X1 or X2?
    // wing 0 (a8): X1 == 48; wing 1 (h8): X2 == 55!
    bool has_w0 = (X1 == 48);
    bool has_w1 = (X2 == 55);
    bool trap_a8 = has_w0 && (J.tu != 1); // dig[0] MUST be 1, knight MUST sit on a8 (56)!
    bool trap_h8 = has_w1 && (J.tu != 2); // dig[1] MUST be 1, knight MUST sit on h8 (63)!
    bool has_f7 = (X1 == 53 || X2 == 53);

    vector<Frame3c> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);

    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int n = dig(m, j);
            if (tag[j/2] == 1 + j%2 && n != 0 && n != 2) ok = false;
            if (j == 0 && has_w0) {
                if (trap_a8) { if (n != 1) ok = false; }
                else         { if (n != 0) ok = false; }
            }
            if (j == 1 && has_w1) {
                if (trap_h8) { if (n != 1) ok = false; }
                else         { if (n != 0) ok = false; }
            }
            if (J.mode == 1 && (HCORN[j] ^ 8) == s && n < 2) ok = false;
            int p_step = HCORN[j] ^ 16;
            bool wing_is_x = (j == 0 && has_w0) || (j == 1 && has_w1);
            if (!wing_is_x && (J.mode != 1 || (HCORN[j] ^ 8) != s)) {
                if (n >= 2 && (p_step == Y1 || p_step == Y2 || p_step == d)) ok = false;
            }
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                int fh = j ? 13 : 53, fs = j ? 21 : 45;
                if (!tag[j] || (!j && has_f7) || (J.mode == 1 && s == fh)) ok = false;
                if (fs == Y1 || fs == Y2 || fs == d) ok = false;
            }
        }
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7), br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);

        bp ^= bit(X1) | bit(X2);
        if (J.mode == 2)      bp |= bit(d) | bit(Y2);
        else if (J.mode == 3) bp |= bit(Y1) | bit(d);
        else {
            bp |= bit(Y1) | bit(Y2);
            if (l) { wp ^= bit(s); wp |= bit(d); }
            else   { bp ^= bit(s); bp |= bit(d); }
        }
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            U& pw = (j < 2) ? bp : wp;
            U& rk = (j < 2) ? br : wr;
            bool wing_is_x = (j == 0 && has_w0) || (j == 1 && has_w1);
            if (wing_is_x) {
                if (n == 1) rk ^= bit(h) | bit(h ^ 1);
            } else if (J.mode == 1 && (h ^ 8) == s) {
                assert(n >= 2);
                if (n == 3) rk ^= bit(h) | bit(h ^ 1);
                if (n == 4) rk ^= bit(h) | bit(h ^ 8);
            } else {
                if (n >= 2) { pw ^= bit(h ^ 8) | bit(h ^ 16); f.mask |= (1 << j); }
                if (n == 1 || n == 3) rk ^= bit(h) | bit(h ^ 1);
                if (n == 4) rk ^= bit(h) | bit(h ^ 8);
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
            for (int j = 0; j < 36; j++) if (jump64[p] & bit(f.sq[j])) f.adj[i] |= bit(j);
        }
        if (trap_a8) { assert(f.ix[56] >= 0); f.req_u_mask |= bit(f.ix[56]); }
        if (trap_h8) { assert(f.ix[63] >= 0); f.req_u_mask |= bit(f.ix[63]); }
        if (J.mode == 2)      f.ban = bit(f.ix[Y1]);
        else if (J.mode == 3) f.ban = bit(f.ix[Y2]);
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
            bool wing_is_x = (j == 0 && has_w0) || (j == 1 && has_w1);
            if (wing_is_x) continue; // wing_x rook stays at corner (if reserved) or neighbor (if corner trapped)
            bool is_s = (J.mode == 1 && (h ^ 8) == s);
            if (!is_s && n < 2) {
                int step_to = h ^ 16;
                if (step_to != Y1 && step_to != Y2 && step_to != d && idx[m + 2*r] >= 0) add_edge(side, m + 2*r, step_to);
            }
            if (tag[side] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(side, m + r, h ^ 1);
            if (n == 1 || n == 3) add_edge(side, m - r, h);
            if (n == 2) add_edge(side, m + 2*r, h ^ 8);
            if (n == 4) add_edge(side, m - 2*r, h);
        }
        for (int j = 0; j < 2; j++) {
            int fh = j ? 13 : 53, fs = j ? 21 : 45;
            if (!tag[j] || (!j && has_f7) || (J.mode == 1 && s == fh)) continue;
            if (!((m / 625 >> j) & 1) && fs != Y1 && fs != Y2 && fs != d && idx[m + (625 << j)] >= 0)
                add_edge(j, m + (625 << j), fs);
        }
        if (J.mode == 1 && l && (s == 9 || s == 14)) {
            int j = (s == 9) ? 2 : 3, n = dig(m, j);
            if (n == 3 || n == 4) {
                int nm = m + (n == 3 ? 1 : -1) * P5[j];
                if (idx[nm] >= 0) {
                    f.bridge = idx[nm];
                    f.bridge_slot = (n == 3) ? f.ix[HCORN[j] ^ 8] : f.ix[HCORN[j] ^ 1];
                    f.sl_src_slot = f.ix[s];
                }
            }
        }
        if (J.mode == 1 && l && s >= 9 && s <= 14 && s != 13) {
            int sec = (s == 9) ? 16 : (s == 10 ? 17 : (s == 11 ? 20 : (s == 12 ? 21 : 23)));
            if (f.ix[s] >= 0 && f.ix[sec] >= 0 && verify_lower_slider_gadget(f, s, sec, bp, wp)) {
                f.sl_src_slot = f.ix[s];
                f.sl_sec = f.ix[sec];
            }
        }
    }

    deque<tuple<int, int, int>> q;
    auto visit = [&](int fi, int turn, int u) {
        auto& f = F[fi];
        if ((pm36[u] & ~f.safe_u) || f.have[turn][u]) return;
        f.have[turn][u] = true;
        q.push_back({fi, turn, u});
    };

    // === STRICT SINGLE-TURN SEEDING ===
    if (J.mode == 1) {
        U w4_ban_sq = compute_w4_ban(s, d, tag[l]);
        bool can_split_dbl = (l == 1) && (d == 25 || d == 26 || d == 27 || d == 28 || d == 30 || (d == 29 && J.tl == 0));
        // Seed from BOTH C1 (undoing C2) AND C2 (undoing C1)!
        pair<pair<int,int>, pair<int,int>> orders[2] = {
            {{X1, Y1}, {X2, Y2}},
            {{X2, Y2}, {X1, Y1}}
        };
        for (int ord = 0; ord < 2; ord++) {
            int Xa = orders[ord].first.first,  Ya = orders[ord].first.second;
            int Xb = orders[ord].second.first, Yb = orders[ord].second.second;
            auto it_vl = VLEFT.find({J.t, Xa, Ya, d});
            const auto* vl_set = (it_vl != VLEFT.end()) ? &it_vl->second : nullptr;
            const unordered_set<VleftKey, VleftHash>* vl_single = nullptr;
            if (can_split_dbl) {
                auto it2 = VLEFT.find({J.t, Xa, Ya, d - 8});
                if (it2 != VLEFT.end()) vl_single = &it2->second;
            }
            for (int fi = 0; fi < (int)F.size(); fi++) {
                const auto& f = F[fi];
                int ixb = f.ix[Xb]; assert(ixb >= 0);
                // When we undo Cb (Xb -> Yb), Xb has Black pawn restored, Yb is empty!
                // Wait: check if the wave4/late(t, Xa, Ya, d) frame is valid:
                //   - For Xa == 48 && tu != 1: wave4/late requires dig[0]==1 and a8 in u_bb!
                //   - For Xa == 55 && tu != 2: wave4/late requires dig[1]==1 and h8 in u_bb!
                //   - Since we ONLY seed when (pm36[u] & req_for_Xa) == req_for_Xa, wait:
                //     what if `u` ALSO has a knight on `Xb`? Can't, Xb has pawn in wave4!
                U req_a = 0;
                if (Xa == 48 && J.tu != 1) req_a |= bit(f.ix[56]);
                if (Xa == 55 && J.tu != 2) req_a |= bit(f.ix[63]);
                U u_forbid = bit(ixb) | ~f.safe_u;
                for (int bsq = 0; bsq < 64; bsq++) if ((w4_ban_sq & bit(bsq)) && f.ix[bsq] >= 0) u_forbid |= bit(f.ix[bsq]);

                if (l == 0) {
                    U bp_w4 = (f.bp ^ bit(Yb)) | bit(Xb);
                    U w4_occ = f.wp | bp_w4 | f.wr | f.br |
                               bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
                    U q_cands = jump64[Yb] & ~w4_occ & ~w4_ban_sq & ~jump64[60];
                    if (!q_cands) continue;
                    for (int u = 0; u < K36; u++) {
                        if ((pm36[u] & u_forbid) || ((pm36[u] & req_a) != req_a)) continue;
                        U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                        U qc = q_cands & ~u_bb;
                        while (qc) {
                            int qsq = pop_lsb(qc);
                            if (vl_set && vl_set->count({f.raw, u_bb, qsq})) continue;
                            visit(fi, 1, u); gs.seeds++; break;
                        }
                    }
                } else {
                    if (!((w4_ban_sq & bit(Yb)) || (jump64[60] & bit(Yb)))) {
                        for (int u = 0; u < K36; u++) {
                            if ((pm36[u] & u_forbid) || ((pm36[u] & req_a) != req_a)) continue;
                            U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                            if (!vl_set || !vl_set->count({f.raw, u_bb, Yb})) {
                                visit(fi, 1, u); gs.seeds++;
                            }
                            if (can_split_dbl && !(u_bb & bit(d)) && Yb != d) {
                                if (!vl_single || !vl_single->count({f.raw, u_bb, Yb})) {
                                    visit(fi, 0, u); gs.seeds++;
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        // Mode 2 (Y1 -> Y1-8) or Mode 3 (Y2 -> Y2-8): target turn = 1!
        // Undo the OTHER capture (Xb -> Yb), landing in enlarged stepped pawn31(Xa_step x d) (landing d < 40,
        // 0 corner suppression, excluding only P31_HOLES!), then 2-ply `1. L: N(q->Yb), 2. U: Xb x Yb` -> turn = 1!
        int Xb = (J.mode == 2) ? X2 : X1;
        int Yb = (J.mode == 2) ? Y2 : Y1;
        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            int ixb = f.ix[Xb]; assert(ixb >= 0);
            U bp_p31 = (f.bp ^ bit(Yb)) | bit(Xb);
            U p31_occ = f.wp | bp_p31 | f.wr | f.br |
                        bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
            U q_cands = jump64[Yb] & ~p31_occ & ~jump64[60];
            if (!q_cands) continue;
            for (int u = 0; u < K36; u++) {
                if ((pm36[u] & ~f.safe_u) || (pm36[u] & bit(ixb))) continue;
                U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                U qc = q_cands & ~u_bb;
                while (qc) {
                    int qsq = pop_lsb(qc);
                    if (P31_HOLES.count({tstr, f.wp, bp_p31, f.wr, f.br, u_bb, bit(qsq)})) continue;
                    visit(fi, 1, u); gs.seeds++; break;
                }
            }
        }
    }

    // === FORWARD BFS ===
    while (!q.empty()) {
        auto [fi, turn, u] = q.front(); q.pop_front();
        const auto& f = F[fi];
        if (turn == 0) {
            for (int i : {pa36[u], pb36[u]}) {
                int other = pa36[u] ^ pb36[u] ^ i;
                U dest = f.adj[i] & ~pm36[u] & f.safe_u;
                while (dest) { int j = pop_lsb(dest); visit(fi, 1, pid36[j][other]); }
            }
        }
        for (auto [nfi, slot] : f.next[turn]) {
            if (!(pm36[u] & bit(slot))) {
                const auto& nf = F[nfi];
                visit(nfi, 1 - turn, pid36[nf.ix[f.sq[pa36[u]]]][nf.ix[f.sq[pb36[u]]]]);
            }
        }
        if (turn == 1 && f.bridge >= 0) {
            U bblock = bit(f.sl_src_slot) | bit(f.bridge_slot);
            if (!(pm36[u] & bblock)) {
                const auto& to = F[f.bridge];
                int nu = pid36[to.ix[f.sq[pa36[u]]]][to.ix[f.sq[pb36[u]]]];
                for (int i : {pa36[nu], pb36[nu]}) {
                    int other = pa36[nu] ^ pb36[nu] ^ i;
                    U z = to.adj[i] & ~pm36[nu] & to.safe_u & ~bit(to.ix[s]);
                    while (z) { int j = pop_lsb(z); visit(f.bridge, 0, pid36[j][other]); }
                }
                for (auto [rfi, sl] : to.next[0]) {
                    if (F[rfi].mask == to.mask && !(pm36[nu] & bit(sl))) {
                        visit(rfi, 0, pid36[F[rfi].ix[to.sq[pa36[nu]]]][F[rfi].ix[to.sq[pb36[nu]]]]);
                    }
                }
            }
        }
        if (turn == 1 && f.sl_sec >= 0) {
            U block = bit(f.sl_src_slot) | bit(f.sl_sec);
            if (!(pm36[u] & block)) {
                bool has_wait = ((f.adj[pa36[u]] | f.adj[pb36[u]]) & ~(pm36[u] | block) & f.safe_u) != 0;
                if (!has_wait) {
                    for (auto [rfi, sl] : f.next[0])
                        if (F[rfi].mask == f.mask && !(pm36[u] & bit(sl))) { has_wait = true; break; }
                }
                if (has_wait) visit(fi, 0, u);
            }
        }
    }

    // === TALLY TARGETS & COMPLETE clean_chess.hpp D1/D2 REPLY CLOSER ===
    int target_turn = 1 - l;
    uint8_t req = req_cr(J.tu, J.tl);
    U w4_ban_sq = (J.mode == 1) ? compute_w4_ban(s, d, tag[l]) : 0;
    string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
    pair<pair<int,int>, pair<int,int>> orders[2] = {
        {{X1, Y1}, {X2, Y2}},
        {{X2, Y2}, {X1, Y1}}
    };

    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        for (int u = 0; u < K36; u++) {
            if (pm36[u] & (f.ban | ~f.safe_u)) continue;
            if ((pm36[u] & f.req_u_mask) != f.req_u_mask) continue;
            gs.targets++;
            if (f.have[target_turn][u]) continue;
            gs.misses_d0++;
            if (J.mode != 1 || l != 1) {
                gs.fail++;
                if (gs.fail_lines.size() < 20)
                    gs.fail_lines.push_back("NON_L1_MISS " + J.name + " t=" + to_string(J.t) + " m=" + to_string(J.mode)
                        + " d=" + to_string(d) + " raw=" + to_string(f.raw)
                        + " u=" + square_name(f.sq[pa36[u]]) + "," + square_name(f.sq[pb36[u]]));
                continue;
            }
            Position pos = build_pos(f, u, 0, J.tu, J.tl);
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
                // (A) Direct IN_BFS_T1
                if (pt == KNIGHT) {
                    int ia = f.ix[mv.to];
                    int other_sq = (f.sq[pa36[u]] == mv.from) ? f.sq[pb36[u]] : f.sq[pa36[u]];
                    int ib = f.ix[other_sq];
                    if (ia >= 0 && ib >= 0 && f.have[1][pid36[ia][ib]]) { gs.d1_bfs++; closed = true; }
                }
                if (!closed && (pt == ROOK || pt == PAWN)) {
                    for (auto [nfi, sl] : f.next[0]) {
                        const auto& nf = F[nfi];
                        if (nf.bp == nxt.pieces(BLACK, PAWN) && nf.br == nxt.pieces(BLACK, ROOK)) {
                            int na = nf.ix[f.sq[pa36[u]]], nb = nf.ix[f.sq[pb36[u]]];
                            if (na >= 0 && nb >= 0 && nf.have[1][pid36[na][nb]]) { gs.d1_bfs++; closed = true; break; }
                        }
                    }
                }
                // (B) 3-ply from wave4/late(t, Xa, Ya, d) (`1. U: mv, 2. L: N(q->Yb), 3. U: Xb x Yb`) — try BOTH orders!
                if (!closed) {
                    U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                    if (!(u_bb & w4_ban_sq)) {
                        for (int ord = 0; ord < 2 && !closed; ord++) {
                            int Xa = orders[ord].first.first,  Ya = orders[ord].first.second;
                            int Xb = orders[ord].second.first, Yb = orders[ord].second.second;
                            if (mv.from == Yb || (u_bb & bit(Xb))) continue;
                            if (Xa == 48 && J.tu != 1 && !(u_bb & bit(56))) continue;
                            if (Xa == 55 && J.tu != 2 && !(u_bb & bit(63))) continue;
                            auto it_vl = VLEFT.find({J.t, Xa, Ya, d});
                            const auto* vl = (it_vl != VLEFT.end()) ? &it_vl->second : nullptr;
                            for (int qsq = 0; qsq < 64 && !closed; qsq++) {
                                if (!(jump64[Yb] & bit(qsq))) continue;
                                if (pos.mailbox[qsq] != 0 || qsq == Xb || (w4_ban_sq & bit(qsq)) || (jump64[60] & bit(qsq))) continue;
                                if (vl && vl->count({f.raw, u_bb, qsq})) continue;
                                Position pre = pos;
                                pre.remove_piece(Yb); pre.put_piece(Xb, BLACK, PAWN);
                                pre.put_piece(qsq, WHITE, KNIGHT);
                                pre.turn = BLACK;
                                if (pre.in_check() || !pre.is_legal(mv)) continue;
                                Position p1 = pre.push(mv);
                                Move m2(qsq, Yb), m3(Xb, Yb);
                                if (!p1.is_legal(m2)) continue;
                                Position p2 = p1.push(m2);
                                if (!p2.is_legal(m3)) continue;
                                Position p3 = p2.push(m3);
                                if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                    (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                    SA63_W4_QUERIES++;
                                    if (!sa63_valid_w4_raw(J.t, Xa, Ya, d, f.raw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3c_w4_3ply_dom"); }
                                    { string e; int er = sa63_encode_w4_pos(pre, J.t, Xa, Ya, d, e);
                                      if (er != f.raw) { SA63_W4_BAD_RAW++; sa63_warn("3c_w4_3ply_raw " + e); } }
                                    gs.d1_w4_3ply++; closed = true; break;
                                }
                            }
                        }
                    }
                }
                // (C) 4-ply from wave4/late(t, Xa, Ya, d2 = mv.to) for ANY ordinary Upper push mv (works even if knight on Xb!)
                if (!closed && pt == PAWN && mv.from != Y1 && mv.from != Y2 && mv.to >= 32 && mv.to < 48) {
                    int d2 = mv.to;
                    int s2 = 48 + (d2 % 8);
                    bool is_open2 = (abs(s2 - d2) == 8) && (s2%8==0 || s2%8==7 || (s2%8==5 && J.tu!=0));
                    if (!is_open2 && s2 != X1 && s2 != X2 && d2 != Y1 && d2 != Y2) {
                        int d_from = s;
                        int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                        if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                        if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21;
                        bool lower_ok = (d_from == s) || (wing_s >= 0 && dig(f.raw, wing_s) >= 2) || (s == 13 && J.tl != 0);
                        if (lower_ok) {
                            int raw2 = f.raw;
                            if (s == 13 && d_from == 21 && !((raw2 / 1250) & 1)) raw2 += 1250;
                            if (d2 == 32 && dig(raw2, 0) < 2) raw2 += 2 * P5[0];
                            if (d2 == 39 && dig(raw2, 1) < 2) raw2 += 2 * P5[1];
                            if (d2 == 37 && J.tu != 0 && ((raw2 / 625) & 1)) raw2 -= 625;
                            U w4_ban2 = compute_w4_ban(s2, d2, J.tu);
                            int u1sq = f.sq[pa36[u]], u2sq = f.sq[pb36[u]];
                            for (int ord = 0; ord < 2 && !closed; ord++) {
                                int Xa = orders[ord].first.first,  Ya = orders[ord].first.second;
                                int Xb = orders[ord].second.first, Yb = orders[ord].second.second;
                                auto it_vl2 = VLEFT.find({J.t, Xa, Ya, d2});
                                const auto* vl2 = (it_vl2 != VLEFT.end()) ? &it_vl2->second : nullptr;
                                for (int which = 0; which < 2 && !closed; which++) {
                                    int usq = which ? u2sq : u1sq, osq = which ? u1sq : u2sq;
                                    if (osq == Xb || (w4_ban2 & bit(osq))) continue;
                                    U adj_m = jump64[usq];
                                    while (adj_m && !closed) {
                                        int u_alt = pop_lsb(adj_m);
                                        if (u_alt == Xb || u_alt == osq || (w4_ban2 & bit(u_alt)) || (jump64[4] & bit(u_alt))) continue;
                                        U u_bb2 = bit(u_alt) | bit(osq);
                                        if (Xa == 48 && J.tu != 1 && !(u_bb2 & bit(56))) continue;
                                        if (Xa == 55 && J.tu != 2 && !(u_bb2 & bit(63))) continue;
                                        Position pre = nxt;
                                        pre.remove_piece(Yb);
                                        pre.remove_piece(usq);
                                        if (pre.mailbox[Xb] != 0 || pre.mailbox[u_alt] != 0) continue;
                                        pre.put_piece(Xb, BLACK, PAWN);
                                        pre.put_piece(u_alt, BLACK, KNIGHT);
                                        pre.remove_piece(d);
                                        if (pre.mailbox[d_from] != 0) continue;
                                        if (abs(d - d_from) == 16 && pre.mailbox[(d + d_from)/2] != 0) continue;
                                        pre.put_piece(d_from, WHITE, PAWN);
                                        pre.turn = WHITE;
                                        U qc = jump64[Yb] & ~pre.occ_all & ~w4_ban2 & ~jump64[60];
                                        while (qc && !closed) {
                                            int qsq = pop_lsb(qc);
                                            if (vl2 && vl2->count({raw2, u_bb2, qsq})) continue;
                                            Position p0 = pre;
                                            p0.put_piece(qsq, WHITE, KNIGHT);
                                            if (p0.in_check()) continue;
                                            Move seq[4] = {Move(qsq, Yb), Move(Xb, Yb), Move(d_from, d), Move(u_alt, usq)};
                                            Position cur = p0; bool good = true;
                                            for (int k = 0; k < 4; k++) {
                                                if (!cur.is_legal(seq[k])) { good = false; break; }
                                                cur = cur.push(seq[k]);
                                            }
                                            if (good && cur.board_fen() == nxt.board_fen() && cur.turn == nxt.turn &&
                                                (cur.castling & req) == req && cur.effective_ep_square() == nxt.effective_ep_square()) {
                                                SA63_W4_QUERIES++;
                                                if (!sa63_valid_w4_raw(J.t, Xa, Ya, d2, raw2)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3c_w4_4ply_dom d2=" + to_string(d2)); }
                                                { string e; int er = sa63_encode_w4_pos(p0, J.t, Xa, Ya, d2, e);
                                                  if (er != raw2) { SA63_W4_BAD_RAW++; sa63_warn("3c_w4_4ply_raw " + e); } }
                                                gs.d1_w4_4ply++; closed = true; break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                // (D) mv == Y1 -> Y1-8 or Y2 -> Y2-8: 4-ply from pawn31(Xa_step x (Ya-8)) (both orders: u_alt->usq before or after)!
                if (!closed && ((mv.from == Y1 && mv.to == Y1 - 8) || (mv.from == Y2 && mv.to == Y2 - 8))) {
                    int Xb = (mv.from == Y1) ? X2 : X1;
                    int Yb = (mv.from == Y1) ? Y2 : Y1;
                    int d_from = s;
                    int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                    if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                    if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21;
                    int u1sq = f.sq[pa36[u]], u2sq = f.sq[pb36[u]];
                    for (int which = 0; which < 2 && !closed; which++) {
                        int usq = which ? u2sq : u1sq, osq = which ? u1sq : u2sq;
                        if (osq == Xb) continue;
                        U adj_m = jump64[usq];
                        while (adj_m && !closed) {
                            int u_alt = pop_lsb(adj_m);
                            if (u_alt == Xb || u_alt == osq || (jump64[4] & bit(u_alt))) continue;
                            Position p_pre = nxt;
                            p_pre.remove_piece(Yb);
                            p_pre.remove_piece(usq);
                            if (p_pre.mailbox[Xb] != 0 || p_pre.mailbox[u_alt] != 0) continue;
                            p_pre.put_piece(Xb, BLACK, PAWN);
                            p_pre.put_piece(u_alt, BLACK, KNIGHT);
                            p_pre.remove_piece(d);
                            if (p_pre.mailbox[d_from] != 0) continue;
                            if (abs(d - d_from) == 16 && p_pre.mailbox[(d + d_from)/2] != 0) continue;
                            p_pre.put_piece(d_from, WHITE, PAWN);
                            p_pre.turn = WHITE;
                            U qc = jump64[Yb] & ~p_pre.occ_all & ~jump64[60];
                            while (qc && !closed) {
                                int qsq = pop_lsb(qc);
                                Position p0 = p_pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                if (p0.in_check()) continue;
                                if (P31_HOLES.count({tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                     p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                     p0.pieces(BLACK, KNIGHT), bit(qsq)})) continue;
                                Move seqs[2][4] = {
                                    {Move(d_from, d), Move(u_alt, usq), Move(qsq, Yb), Move(Xb, Yb)},
                                    {Move(qsq, Yb), Move(Xb, Yb), Move(d_from, d), Move(u_alt, usq)}
                                };
                                for (int ord = 0; ord < 2 && !closed; ord++) {
                                    Position cur = p0; bool good = true;
                                    for (int k = 0; k < 4; k++) {
                                        if (!cur.is_legal(seqs[ord][k])) { good = false; break; }
                                        cur = cur.push(seqs[ord][k]);
                                    }
                                    if (good && cur.board_fen() == nxt.board_fen() && cur.turn == nxt.turn &&
                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt.effective_ep_square()) {
                                        sa63_check_p31_pos(p0, tstr, "3c_d1_p31"); gs.d1_p31_4ply++; closed = true; break;
                                    }
                                }
                            }
                        }
                    }
                }
                // (E) Depth-2 closer for the parity-locked d==22 (g2-g3) u={g1, h1} raw>=500 trap (when 2 free knights!)
                if (!closed && d == 22 && f.sq[pa36[u]] == 6 && f.sq[pb36[u]] == 7 && dig(f.raw, 3) == 4 &&
                    ((mv.from == Y1 && mv.to == Y1 - 8) || (mv.from == Y2 && mv.to == Y2 - 8))) {
                    int Xb = (mv.from == Y1) ? X2 : X1;
                    int Yb = (mv.from == Y1) ? Y2 : Y1;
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
                        // 3-ply from pawn31 (m2 == g3-g4, a2-a3, f2-f3)
                        if (m2 == Move(22, 30) || m2 == Move(8, 16) || m2 == Move(13, 21)) {
                            Position pre = nxt2;
                            pre.remove_piece(Yb); pre.put_piece(Xb, BLACK, PAWN);
                            Move g_mv = (m2 == Move(22, 30)) ? Move(14, 30) : Move(14, 22);
                            pre.remove_piece(g_mv.to); pre.put_piece(14, WHITE, PAWN);
                            pre.turn = WHITE;
                            U qc = jump64[Yb] & ~pre.occ_all & ~jump64[60];
                            while (qc && !ok2) {
                                int qsq = pop_lsb(qc);
                                Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                if (p0.in_check()) continue;
                                if (P31_HOLES.count({tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                     p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                     p0.pieces(BLACK, KNIGHT), bit(qsq)})) continue;
                                Move seq[3] = {Move(qsq, Yb), Move(Xb, Yb), g_mv};
                                Position cur = p0; bool good = true;
                                for (int k = 0; k < 3; k++) {
                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                    cur = cur.push(seq[k]);
                                }
                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                    gs.d2_p31++; ok2 = true; break;
                                }
                            }
                        }
                        // 5-ply from pawn31 (`1. L: N(q->Yb), 2. U: Ng3-h1, 3. L: g2-g3, 4. U: Xb x Yb, 5. L: m2`)!
                        if (!ok2) {
                            Position pre = nxt;
                            pre.remove_piece(Yb); pre.put_piece(Xb, BLACK, PAWN);
                            pre.remove_piece(22); pre.put_piece(14, WHITE, PAWN);
                            pre.remove_piece(7);  pre.put_piece(22, BLACK, KNIGHT);
                            pre.turn = WHITE;
                            U qc = jump64[Yb] & ~pre.occ_all & ~jump64[60];
                            while (qc && !ok2) {
                                int qsq = pop_lsb(qc);
                                Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                if (p0.in_check()) continue;
                                if (P31_HOLES.count({tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                     p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                     p0.pieces(BLACK, KNIGHT), bit(qsq)})) continue;
                                Move seq[5] = {Move(qsq, Yb), Move(22, 7), Move(14, 22), Move(Xb, Yb), m2};
                                Position cur = p0; bool good = true;
                                for (int k = 0; k < 5; k++) {
                                    if (!cur.is_legal(seq[k])) { good = false; break; }
                                    cur = cur.push(seq[k]);
                                }
                                if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                    (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                    gs.d2_p31++; ok2 = true; break;
                                }
                            }
                        }
                        if (!ok2) {
                            all_d2_ok = false;
                            if (gs.fail_lines.size() < 30) {
                                ostringstream os;
                                os << "D2_FAIL " << J.name << " t=" << J.t << " d=" << d << " raw=" << f.raw
                                   << " mv=" << mv.to_uci() << " m2=" << m2.to_uci() << " fen=" << nxt2.fen();
                                gs.fail_lines.push_back(os.str());
                            }
                        }
                    }
                    if (all_d2_ok) closed = true;
                }
                if (!closed) {
                    gs.fail++;
                    if (gs.fail_lines.size() < 30) {
                        ostringstream os;
                        os << "D1_FAIL " << J.name << " t=" << J.t << " d=" << d << " raw=" << f.raw
                           << " mv=" << mv.to_uci() << " fen=" << nxt.fen();
                        gs.fail_lines.push_back(os.str());
                    }
                }
            }
        }
    }
    return gs;
}

int main() {
    init_all();
    struct PairSpec { string name; int X1, Y1, X2, Y2; vector<int> tus; };
    vector<PairSpec> specs = {
        {"a7b6_h7g6", 48, 41, 55, 46, {0, 1, 2}},
        {"a7b6_f7e6", 48, 41, 53, 44, {1, 2}},
        {"a7b6_f7g6", 48, 41, 53, 46, {1, 2}},
        {"f7e6_h7g6", 53, 44, 55, 46, {1, 2}},
    };

    vector<Job3c> unlock_jobs, postd_jobs;
    int pair_tag_cnt = 0;
    for (const auto& sp : specs) {
        for (int tu : sp.tus) {
            for (int tl : {0, 1, 2}) {
                int t = tu * 10 + tl;
                if (t == 0) continue;
                pair_tag_cnt++;
                int tag[2] = {tu, tl};
                // Pre-D Nh8-f7 quiet corner-unlock exit (only when h7xg6 is present AND tu == 1!)
                if (sp.X2 == 55 && tu == 1) {
                    unlock_jobs.push_back({sp.name, t, tu, tl, sp.X1, sp.Y1, sp.X2, sp.Y2, 0, 53});
                }
                // Mode 2 & Mode 3: displaced pawn pushes Y1->Y1-8 and Y2->Y2-8
                postd_jobs.push_back({sp.name, t, tu, tl, sp.X1, sp.Y1, sp.X2, sp.Y2, 2, sp.Y1 - 8});
                postd_jobs.push_back({sp.name, t, tu, tl, sp.X1, sp.Y1, sp.X2, sp.Y2, 3, sp.Y2 - 8});
                // Mode 1: all non-displaced ordinary pushes D
                for (int d = 16; d < 48; d++) {
                    int l = (d < 32);
                    int s = (l ? 8 : 48) + d % 8;
                    if (!l && (s == sp.X1 || s == sp.X2 || s == sp.Y1 + 8 || s == sp.Y2 + 8)) continue;
                    if (abs(s - d) == 8 && (s%8==0 || s%8==7 || (s%8==5 && tag[l]!=0))) continue;
                    if (d == sp.Y1 || d == sp.Y2) continue;
                    if (abs(s - d) == 16 && ((s+d)/2 == sp.Y1 || (s+d)/2 == sp.Y2)) continue;
                    postd_jobs.push_back({sp.name, t, tu, tl, sp.X1, sp.Y1, sp.X2, sp.Y2, 1, d});
                }
            }
        }
    }
    assert(pair_tag_cnt == 26 && unlock_jobs.size() == 6);
    // Phase 0: Pre-D Immediate-at-C2 filter for ALL un-trapped / tu==0 second captures across all 4 pairs x 8 tags!
    vector<ImmC2Job> imm_jobs;
    for (const auto& sp : specs) {
        // Test BOTH capture orders (C1=1st, C2=2nd) and (C2=1st, C1=2nd) across ALL 8 nonzero tags!
        for (int tu : {0, 1, 2}) {
            for (int tl : {0, 1, 2}) {
                int t = tu * 10 + tl;
                if (t == 0) continue;
                pair<pair<int,int>, pair<int,int>> ords[2] = {
                    {{sp.X1, sp.Y1}, {sp.X2, sp.Y2}},
                    {{sp.X2, sp.Y2}, {sp.X1, sp.Y1}}
                };
                for (int o = 0; o < 2; o++) {
                    int X1 = ords[o].first.first,  Y1 = ords[o].first.second;
                    int X2 = ords[o].second.first, Y2 = ords[o].second.second;
                    // C1 must be a valid 31-piece home-diagonal exclusion (so f7 requires tu != 0)
                    if (X1 == 53 && tu == 0) continue;
                    // C2 must have an unexcluded regime (a7b6 when tu!=1, h7g6 when tu!=2, f7e6/f7g6 when tu==0)!
                    bool c2_unexcl = (X2 == 48 && tu != 1) || (X2 == 55 && tu != 2) || (X2 == 53 && tu == 0);
                    if (!c2_unexcl) continue;
                    imm_jobs.push_back({sp.name + (o ? "_rev" : "_fwd"), t, tu, tl, X1, Y1, X2, Y2});
                }
            }
        }
    }
    cout << "Built " << imm_jobs.size() << " Phase-0 Imm-at-C2 jobs + " << pair_tag_cnt
         << " (pair,tag) cases: " << unlock_jobs.size()
         << " Nh8-f7 unlock jobs + " << postd_jobs.size() << " post-D jobs.\n" << flush;

    omp_set_num_threads(4);
    vector<Out3c> i_outs(imm_jobs.size());
    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < (int)imm_jobs.size(); i++) i_outs[i] = run_imm_c2(imm_jobs[i]);
    long long itar = 0, imiss = 0, ifail = 0;
    for (const auto& o : i_outs) { itar += o.targets; imiss += o.misses_d0; ifail += o.fail; }
    cout << "Phase 0 (Pre-D Imm-at-C2 Unexcluded, " << imm_jobs.size() << " jobs): targets=" << itar
         << " d0_miss=" << imiss << " FAIL=" << ifail << "\n" << flush;
    for (const auto& o : i_outs) for (const auto& l : o.fail_lines) cout << "  " << l << "\n";
    // Phase 1: Pre-D Nh8-f7 unlock exits
    vector<Out3c> u_outs(unlock_jobs.size());
    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < (int)unlock_jobs.size(); i++) u_outs[i] = run_nh8f7_unlock(unlock_jobs[i]);
    long long utar = 0, umiss = 0, ufail = 0;
    for (const auto& o : u_outs) { utar += o.targets; umiss += o.misses_d0; ufail += o.fail; }
    cout << "Phase 1 (Pre-D Nh8-f7 Unlock, 6 jobs): targets=" << utar << " d0_miss=" << umiss << " FAIL=" << ufail << "\n" << flush;
    for (const auto& o : u_outs) for (const auto& l : o.fail_lines) cout << "  " << l << "\n";

    // Phase 2: ALL post-D jobs (Mode 1 + Mode 2 + Mode 3)
    vector<Out3c> outs(postd_jobs.size());
    #pragma omp parallel for schedule(dynamic, 4)
    for (int i = 0; i < (int)postd_jobs.size(); i++) outs[i] = run_postd(postd_jobs[i]);

    long long t_tar = 0, t_d0 = 0, t_cap = 0, t_lose = 0, t_chk = 0;
    long long t_bfs = 0, t_w43 = 0, t_w44 = 0, t_p31 = 0, t_fail = 0;
    long long t_d2p = 0, t_d2c = 0, t_d2l = 0, t_d2k = 0, t_d2p31 = 0;
    for (const auto& o : outs) {
        t_tar += o.targets; t_d0 += o.misses_d0;
        t_cap += o.d1_cap; t_lose += o.d1_lose; t_chk += o.d1_chk;
        t_bfs += o.d1_bfs; t_w43 += o.d1_w4_3ply; t_w44 += o.d1_w4_4ply;
        t_p31 += o.d1_p31_4ply; t_fail += o.fail;
        t_d2p += o.d2_parents; t_d2c += o.d2_cap; t_d2l += o.d2_lose;
        t_d2k += o.d2_chk; t_d2p31 += o.d2_p31;
    }

    cout << "========================================================\n";
    cout << "COMPLETE III-preD `3c_dbl_home_UU` Results (26/26 pair-tags, " << postd_jobs.size() << " post-D jobs):\n";
    cout << "  preD_immC2_tar  = " << itar << " (FAIL=" << ifail << ")\n";
    cout << "  preD_unlock_tar = " << utar << " (FAIL=" << ufail << ")\n";
    cout << "  postD_targets   = " << t_tar << "\n";
    cout << "  d0_misses       = " << t_d0 << "\n";
    cout << "  d1_cap          = " << t_cap << "\n";
    cout << "  d1_lose_tag     = " << t_lose << "\n";
    cout << "  d1_chk_forced   = " << t_chk << "\n";
    cout << "  d1_bfs_t1       = " << t_bfs << "\n";
    cout << "  d1_w4_3ply      = " << t_w43 << "\n";
    cout << "  d1_w4_4ply      = " << t_w44 << "\n";
    cout << "  d1_p31_4ply     = " << t_p31 << "\n";
    cout << "  d2_parents      = " << t_d2p << " (cap=" << t_d2c << " lose=" << t_d2l << " chk=" << t_d2k
         << " p31=" << t_d2p31 << ")\n";
    cout << "  POSTD_FAILS     = " << t_fail << "\n";
    cout << "  TOTAL_FAILS     = " << (ifail + ufail + t_fail) << "\n";
    cout << "========================================================\n";
    int shown = 0;
    for (const auto& o : outs) for (const auto& l : o.fail_lines) if (shown++ < 60) cout << "  " << l << "\n";
    cout << "SA63_AUDIT_3C: castling=" << SA63_CASTLING_SEEN << " w4_q=" << SA63_W4_QUERIES
         << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN << " w4_bad_raw=" << SA63_W4_BAD_RAW
         << " p31_q=" << SA63_P31_QUERIES << " p31_bad_fam=" << SA63_P31_BAD_FAM
         << " p31_bad_frame=" << SA63_P31_BAD_FRAME << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return (ifail + ufail + t_fail) == 0 ? 0 : 1;
}
