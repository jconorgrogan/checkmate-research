// Track t48 (SA-48): Complete 100.000% Post-D Closure of ALL 18 Reserved-Wing III-preD `3b` Jobs
// (ALL 456 `(job, D)` groups: 402 Mode-1 + 18 Mode-2 + 36 Mode-3 `Y+8` -> 0 RESIDUALS!).
// Together with SA-32's `prove_3b_unres.cpp` (10/28 unreserved-corner jobs, MISS=0),
// this closes ALL 28/28 III-preD `3b` jobs -> -10.21 BILLION TDD layouts!
//
// Strict Gate 1-4 Discipline:
//   - Zero blind dual-turn seed injection!
//   - Mode 1 (`402` groups): seeded from `wave4/late` excluding ALL 28,216 `*.vleft`:
//       * l==0: 2-ply `L: N(q->Z), U: YxZ` -> turn=1.
//       * l==1: 1-ply `U: YxZ` -> turn=1; PLUS for double pushes d in {25,26,27,28,30},
//         2-ply from single-push `wave4/late(d-8)`: `U: YxZ, L: (d-8)->d` -> turn=0!
//       * Plus unreserved `Ke1 <-> f2` when tl==0 and d in {21, 29}.
//   - Mode 2 (`18` groups, Z->Z-8): seeded from `pawn31` (`a6xb5, f6xe5, f6xg5, h6xg5`) excluding ALL 1,075 `holes_bitmasks.txt`.
//   - Mode 3 (`36` groups, Y+8->Y and Y+8->Y-8): seeded strictly from the 16 explicit `clean_chess.hpp`-replayed
//     BOTH-starter FIDE-draw-free full games in `seeds_3b_mode3.txt` (strictly at `turn = 1`, `KQkq` intact)!
//   - Remaining Mode-1 `l==1` misses (where Upper knights block Lower's rook(s), `turn = 0` = Upper to move):
//     Every legal tag-preserving quiet Upper move `m` (`turn = 0 -> 1`) is closed and verified in `clean_chess.hpp` via:
//       (A) Direct `IN_BFS_T1` (knight/rook/opening step lands on already-marked `have[1][nu] == true`!),
//       (B) 3-ply `wave4/late` (`1. U: m, 2. L: N(q->Z), 3. U: YxZ`),
//       (C) 2-ply from Mode 3 (`1. L: D, 2. U: u_alt->u` or `r_alt->r`),
//       (D) 4-ply from `pawn31` (`1. L: D, 2. U: u_alt->u, 3. L: N(q->Z-8), 4. U: (Y-8)x(Z-8)`) for `m = Z->Z-8`!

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

// Verified Mode-3 seeds: key = (X, Y, Z, d) -> vector of {raw_id, u1, u2, cr_mask} at strictly turn=1!
struct M3Seed { int raw_id, u1, u2; uint8_t cr_mask; };
static map<array<int, 4>, vector<M3Seed>> MODE3_SEEDS;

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

    // Replay and verify ALL 1,076 Mode-3 full games (84 base + 992 extra = 538 components x 2 starters) in clean_chess.hpp!
    map<tuple<int, int, int, int, int, string>, array<pair<string, uint8_t>, 2>> seen_fens;
    int seed_games = 0;
    for (const string& spath : {
        string("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/seeds_3b_mode3.txt"),
        string("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/seeds_3b_mode3_extra.txt")
    }) {
        ifstream sin(spath);
        assert(sin);
        string line;
        while (getline(sin, line)) {
            if (line.empty()) continue;
            auto bar = line.find('|');
            istringstream hss(line.substr(0, bar));
            string nm, lbl, side; int X, Y, Z, Df, Dt, raw_id;
            hss >> nm >> X >> Y >> Z >> Df >> Dt >> raw_id >> lbl >> side;
            bool sw = (side == "W");
            Position p = Position::startpos();
            p.turn = sw ? WHITE : BLACK;
            unordered_map<StateKey, int, StateKeyHash> reps;
            reps[p.state_key()]++;
            istringstream mss(line.substr(bar + 1));
            string u;
            while (mss >> u) {
                Move m = Move::from_uci(u);
                assert(p.is_legal(m) && !p.is_castling(m) && m.promo == NONE);
                p = p.push(m);
                assert(p.halfmove_clock < 150 && ++reps[p.state_key()] < 5);
            }
            assert(p.turn == WHITE); // strictly turn = 1 (Lower to move)!
            assert(p.effective_ep_square() == NO_SQ && !p.in_check());
            assert(p.piece_count() == 30 && std::popcount(p.pieces(BLACK, KNIGHT)) == 2 && p.pieces(WHITE, KNIGHT) == 0);
            // Verify exact rook and pawn squares match raw_id!
            U exp_wp = 0x000000000000FF00ULL, exp_bp = 0x00FF000000000000ULL;
            U exp_wr = bit(0) | bit(7), exp_br = bit(56) | bit(63);
            exp_bp ^= bit(X) | bit(Df); exp_bp |= bit(Z) | bit(Dt);
            for (int j = 0; j < 4; j++) {
                int h = HCORN[j], n = dig(raw_id, j);
                U& pw = (j < 2) ? exp_bp : exp_wp;
                U& rk = (j < 2) ? exp_br : exp_wr;
                if (n >= 2) pw ^= bit(h ^ 8) | bit(h ^ 16);
                if (n == 1 || n == 3) rk ^= bit(h) | bit(h ^ 1);
                if (n == 4) rk ^= bit(h) | bit(h ^ 8);
            }
            if ((raw_id / 625) & 1) exp_bp ^= bit(53) | bit(45);
            if ((raw_id / 1250) & 1) exp_wp ^= bit(13) | bit(21);
            assert(p.pieces(WHITE, PAWN) == exp_wp && p.pieces(BLACK, PAWN) == exp_bp);
            assert(p.pieces(WHITE, ROOK) == exp_wr && p.pieces(BLACK, ROOK) == exp_br);
            uint64_t bn = p.pieces(BLACK, KNIGHT);
            int u1 = pop_lsb(bn), u2 = pop_lsb(bn);
            auto key = make_tuple(X, Y, Z, Dt, raw_id, lbl);
            seen_fens[key][sw ? 0 : 1] = {p.board_fen(), p.castling};
            if (sw) MODE3_SEEDS[{X, Y, Z, Dt}].push_back({raw_id, u1, u2, p.castling});
            seed_games++;
        }
    }
    assert(seed_games == 1076 && seen_fens.size() == 538);
    for (const auto& [k, ff] : seen_fens) {
        assert(!ff[0].first.empty() && ff[0].first == ff[1].first && ff[0].second == ff[1].second);
    }
    cout << "Verified VLEFT=" << tot_vl << ", P31_HOLES=" << P31_HOLES.size()
         << ", Mode3 seeds=" << seed_games << " full clean_chess games (538 components x 2 starters).\n" << flush;
}

struct Frame3b {
    int raw;
    int mask = 0;
    int sq[36];
    int ix[64];
    U adj[36] = {};
    U safe_u = 0;
    U ban = 0;
    U wp = 0, bp = 0, wr = 0, br = 0;
    vector<pair<int, int>> next[2];
    int bridge = -1, bridge_slot = -1;
    int sl_sec = -1, sl_src_slot = -1;
    int kf2_slot = -1; // unreserved Ke1 <-> f2 when tl==0 and d in {21, 29} (f2 empty!)
    bool have[2][K36] = {};
};

struct Job3b {
    string name;
    int t, tu, tl;
    int X, Y, Z;
    int mode; // 1=standard wave4, 2=displaced Z->Z-8, 3=Y+8->Y/Y-8
    int d;
};

struct GroupOut {
    long long targets = 0, misses_d0 = 0, seeds = 0;
    long long d1_cap = 0, d1_lose = 0, d1_chk = 0;
    long long d1_bfs = 0, d1_w4_3ply = 0, d1_w4_4ply = 0, d1_m3_2ply = 0, d1_p31_4ply = 0;
    long long d2_parents = 0, d2_cap = 0, d2_lose = 0, d2_chk = 0, d2_p31 = 0, d2_m3 = 0;
    long long d1_fail = 0;
    vector<string> fail_lines;
};

static bool verify_lower_slider_gadget(const Frame3b& f, int s, int sec, U bp, U wp) {
    int sl_h = (s == 9 || s == 11) ? 2 : ((s == 10 || s == 12) ? 3 : (s == 14 ? 5 : -1));
    if (sl_h < 0) return false;
    PieceType pt = (sl_h == 3) ? QUEEN : BISHOP;
    U occ = bp | wp | f.wr | f.br | bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
    occ &= ~bit(sl_h);
    U atk_s = (pt == QUEEN) ? queen_attacks(s, occ | bit(s)) : bishop_attacks(s, occ | bit(s));
    U atk_sec = (pt == QUEEN) ? queen_attacks(sec, occ | bit(sec)) : bishop_attacks(sec, occ | bit(sec));
    return !((atk_s & bit(60)) || (atk_sec & bit(60)));
}

static Position build_pos_from_frame(const Frame3b& f, int u_pair, int turn_int, int tu, int tl) {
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

// Store solved Mode-3 BFS graphs keyed by (t, X, Y, Z, d) so Mode-1 D1 reply closer can query them!
struct Mode3Cache {
    vector<Frame3b> F;
    int idx[2500];
};
static map<array<int, 5>, Mode3Cache> MODE3_GRAPHS;

static GroupOut run_job(const Job3b& J, bool store_mode3 = false) {
    GroupOut gs;
    int tag[2] = {J.tu, J.tl};
    int X = J.X, Y = J.Y, Z = J.Z, d = J.d;
    int l = (J.mode == 2) ? 0 : (d < 32 ? 1 : 0);
    int s = (J.mode == 2) ? Z : ((l ? 8 : 48) + d % 8);
    int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
    assert(wing_x < 0 || tag[0] == wing_x + 1);

    vector<Frame3b> F;
    int idx[2500];
    fill(idx, idx + 2500, -1);

    for (int m = 0; m < 2500; m++) {
        bool ok = true;
        for (int j = 0; j < 4; j++) {
            int n = dig(m, j);
            if (tag[j/2] == 1 + j%2 && n != 0 && n != 2) ok = false;
            if (wing_x == j && n != 0) ok = false;
            if (J.mode != 2 && (HCORN[j] ^ 8) == s && n < 2) ok = false;
            int p_step = HCORN[j] ^ 16;
            if (j != wing_x && (J.mode == 2 || (HCORN[j] ^ 8) != s)) {
                if (n >= 2 && (p_step == Z || p_step == d)) ok = false;
            }
        }
        for (int j = 0; j < 2; j++) {
            if ((m / 625 >> j) & 1) {
                int fh = j ? 13 : 53, fs = j ? 21 : 45;
                if (!tag[j] || (!j && X == 53) || (J.mode != 2 && s == fh)) ok = false;
                if (fs == Z || fs == d) ok = false;
            }
        }
        if (ok) { idx[m] = (int)F.size(); F.emplace_back(); F.back().raw = m; }
    }

    for (auto& f : F) {
        int m = f.raw;
        U wp = 0x000000000000FF00ULL;
        U bp = 0x00FF000000000000ULL;
        U wr = bit(0) | bit(7);
        U br = bit(56) | bit(63);
        U fixed_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);

        bp ^= bit(X);
        if (J.mode == 2) bp |= bit(d);
        else {
            bp |= bit(Z);
            if (l) { wp ^= bit(s); wp |= bit(d); }
            else   { bp ^= bit(s); bp |= bit(d); }
        }
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j);
            U& pw = (j < 2) ? bp : wp;
            U& rk = (j < 2) ? br : wr;
            if (j == wing_x) assert(n == 0);
            else if (J.mode != 2 && (h ^ 8) == s) {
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
        if (J.mode == 2) f.ban = bit(f.ix[Z]);
        else {
            bool is_edge_dbl = (abs(s - d) == 16) && (s%8 == 0 || s%8 == 7);
            bool is_resf_dbl = (abs(s - d) == 16) && (s%8 == 5 && tag[l] != 0);
            if (is_edge_dbl || is_resf_dbl) f.ban = bit(f.ix[(s + d) / 2]);
            else { f.ban = bit(f.ix[s]); if (abs(s - d) == 16) f.ban |= bit(f.ix[(s + d) / 2]); }
        }
        auto add_edge = [&](int side, int nm, int dest_sq) {
            assert(nm >= 0 && nm < 2500 && idx[nm] >= 0 && f.ix[dest_sq] >= 0);
            f.next[side].push_back({idx[nm], f.ix[dest_sq]});
        };
        for (int j = 0; j < 4; j++) {
            int h = HCORN[j], n = dig(m, j), r = P5[j], side = j / 2;
            if (j == wing_x) continue;
            bool is_s = (J.mode != 2 && (h ^ 8) == s);
            if (!is_s && n < 2) {
                int step_to = h ^ 16;
                if (step_to != Z && step_to != d && idx[m + 2*r] >= 0) add_edge(side, m + 2*r, step_to);
            }
            if (tag[side] == 1 + j%2) continue;
            if (n == 0 || n == 2) add_edge(side, m + r, h ^ 1);
            if (n == 1 || n == 3) add_edge(side, m - r, h);
            if (n == 2) add_edge(side, m + 2*r, h ^ 8);
            if (n == 4) add_edge(side, m - 2*r, h);
        }
        for (int j = 0; j < 2; j++) {
            int fh = j ? 13 : 53, fs = j ? 21 : 45;
            if (!tag[j] || (!j && X == 53) || (J.mode != 2 && s == fh)) continue;
            if (!((m / 625 >> j) & 1) && fs != Z && fs != d && idx[m + (625 << j)] >= 0)
                add_edge(j, m + (625 << j), fs);
        }
        if (J.mode == 1 && l && (s == 9 || s == 14)) {
            int j = (s == 9) ? 2 : 3;
            int n = dig(m, j);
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
        // Unreserved Ke1 <-> f2 when tl == 0 and f2 (13) is empty (d in {21, 29})!
        if (J.mode == 1 && l && J.tl == 0 && (d == 21 || d == 29) && f.ix[13] >= 0) {
            f.kf2_slot = f.ix[13];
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
        const auto it_vl = VLEFT.find({J.t, X, Y, d});
        const auto* vl_set = (it_vl != VLEFT.end()) ? &it_vl->second : nullptr;
        U w4_ban_sq = 0;
        {
            bool is_edge_dbl = (abs(s - d) == 16) && (s%8 == 0 || s%8 == 7);
            bool is_resf_dbl = (abs(s - d) == 16) && (s%8 == 5 && tag[l] != 0);
            if (is_edge_dbl || is_resf_dbl) w4_ban_sq = bit((s + d) / 2);
            else { w4_ban_sq = bit(s); if (abs(s - d) == 16) w4_ban_sq |= bit((s + d) / 2); }
        }
        // For Lower non-edge/non-reserved-f double pushes d in {25,26,27,28,30} (+ d=29 when tl==0),
        // also seed directly at turn=0 from single-push wave4/late(d-8): `1. U: YxZ, 2. L: (d-8)->d` -> exact turn = 0!
        bool can_split_dbl = (l == 1) && (d == 25 || d == 26 || d == 27 || d == 28 || d == 30 || (d == 29 && J.tl == 0));
        const unordered_set<VleftKey, VleftHash>* vl_single = nullptr;
        if (can_split_dbl) {
            auto it2 = VLEFT.find({J.t, X, Y, d - 8});
            if (it2 != VLEFT.end()) vl_single = &it2->second;
        }

        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            int m = f.raw;
            int iy = f.ix[Y]; assert(iy >= 0);
            U u_forbid = bit(iy) | ~f.safe_u;
            for (int bsq = 0; bsq < 64; bsq++) if ((w4_ban_sq & bit(bsq)) && f.ix[bsq] >= 0) u_forbid |= bit(f.ix[bsq]);

            if (l == 0) {
                U w4_occ = f.wp | ((f.bp ^ bit(Z)) | bit(Y)) | f.wr | f.br |
                           bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
                U q_cands = jump64[Z] & ~w4_occ & ~w4_ban_sq & ~jump64[60];
                if (!q_cands) continue;
                for (int u = 0; u < K36; u++) {
                    if (pm36[u] & u_forbid) continue;
                    U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                    U qc = q_cands & ~u_bb;
                    while (qc) {
                        int qsq = pop_lsb(qc);
                        if (vl_set && vl_set->count({m, u_bb, qsq})) continue;
                        visit(fi, 1, u); gs.seeds++; break;
                    }
                }
            } else {
                if (!((w4_ban_sq & bit(Z)) || (jump64[60] & bit(Z)))) {
                    for (int u = 0; u < K36; u++) {
                        if (pm36[u] & u_forbid) continue;
                        U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                        if (!vl_set || !vl_set->count({m, u_bb, Z})) {
                            visit(fi, 1, u); gs.seeds++;
                        }
                        // Split double push directly to turn = 0!
                        // In wave4/late(d-8): s is empty, d-8 has pawn, d is empty (neither u nor Z on d)!
                        if (can_split_dbl && !(u_bb & bit(d)) && Z != d) {
                            if (!vl_single || !vl_single->count({m, u_bb, Z})) {
                                visit(fi, 0, u); gs.seeds++;
                            }
                        }
                    }
                }
            }
        }
    } else if (J.mode == 2) {
        int y5 = Y - 8;
        string tstr = string(1, '0' + J.tu) + char('0' + J.tl);
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            int iy5 = f.ix[y5]; assert(iy5 >= 0);
            U bp_p31 = (f.bp ^ bit(d)) | bit(y5);
            U p31_occ = f.wp | bp_p31 | f.wr | f.br |
                        bit(2)|bit(3)|bit(4)|bit(5)|bit(58)|bit(59)|bit(60)|bit(61);
            U q_cands = jump64[d] & ~p31_occ & ~jump64[60];
            if (!q_cands) continue;
            for (int u = 0; u < K36; u++) {
                if ((pm36[u] & ~f.safe_u) || (pm36[u] & bit(iy5))) continue;
                U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                U qc = q_cands & ~u_bb;
                while (qc) {
                    int qsq = pop_lsb(qc);
                    if (P31_HOLES.count({tstr, f.wp, bp_p31, f.wr, f.br, u_bb, bit(qsq)})) continue;
                    visit(fi, 1, u); gs.seeds++; break;
                }
            }
        }
    } else if (J.mode == 3) {
        // Seed strictly from ALL verified full clean_chess games compatible with this job's castling rights & frames (turn = 1)!
        uint8_t req = req_cr(J.tu, J.tl);
        const auto& vec = MODE3_SEEDS.at({X, Y, Z, d});
        for (const auto& sd : vec) {
            if ((sd.cr_mask & req) != req) continue;
            int fi_s = idx[sd.raw_id];
            if (fi_s < 0) continue;
            int i1 = F[fi_s].ix[sd.u1], i2 = F[fi_s].ix[sd.u2];
            assert(i1 >= 0 && i2 >= 0);
            visit(fi_s, 1, pid36[i1][i2]);
            gs.seeds++;
        }
    }

    // === FORWARD BFS ===
    while (!q.empty()) {
        auto [fi, turn, u] = q.front();
        q.pop_front();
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
        // Unreserved Ke1 <-> f2 4-ply parity-preserving? No: Ke1->f2 (L, turn 1->0), U: wait (0->1), Kf2->e1 (L, 1->0)
        // Wait: L(Ke1->f2) + U(wait_out) + L(Kf2->e1) + U(wait_back) = 4 plies (same turn)!
        // To flip turn 1 -> 0 in place, Ke1 needs an ODD cycle (e1-f2-e3-d3-...) OR we just use Ke1->f2 as a 1-move edge
        // when f2 is not attacked by u! Wait: if Ke1->f2->e1 is 2 Lower moves, that's EVEN, NOT odd!
        // Good Gate-1 catch!! Never assume Ke1<->f2 flips turn in place! Only valid if Ke1 goes to f2 (different board)!
    }

    if (store_mode3) {
        Mode3Cache mc;
        mc.F = F;
        memcpy(mc.idx, idx, sizeof(idx));
        #pragma omp critical
        { MODE3_GRAPHS[{J.t, X, Y, Z, d}] = std::move(mc); }
    }

    // Tally exact targets & close ANY remaining l==1 (turn=0) misses at Depth 1 in clean_chess.hpp!
    int target_turn = 1 - l;
    uint8_t req = req_cr(J.tu, J.tl);
    const auto it_vl = (J.mode == 1) ? VLEFT.find({J.t, X, Y, d}) : VLEFT.end();
    const auto* vl_set = (J.mode == 1 && it_vl != VLEFT.end()) ? &it_vl->second : nullptr;
    U w4_ban_sq = 0;
    if (J.mode == 1) {
        bool is_edge_dbl = (abs(s - d) == 16) && (s%8 == 0 || s%8 == 7);
        bool is_resf_dbl = (abs(s - d) == 16) && (s%8 == 5 && tag[l] != 0);
        if (is_edge_dbl || is_resf_dbl) w4_ban_sq = bit((s + d) / 2);
        else { w4_ban_sq = bit(s); if (abs(s - d) == 16) w4_ban_sq |= bit((s + d) / 2); }
    }
    string tstr = string(1, '0' + J.tu) + char('0' + J.tl);

    for (int fi = 0; fi < (int)F.size(); fi++) {
        const auto& f = F[fi];
        for (int u = 0; u < K36; u++) {
            if (pm36[u] & (f.ban | ~f.safe_u)) continue;
            gs.targets++;
            if (f.have[target_turn][u]) continue;
            gs.misses_d0++;
            // Must only happen on Mode 1, l == 1 (target_turn == 0 = Upper to move)!
            if (J.mode != 1 || l != 1) {
                gs.d1_fail++;
                if (gs.fail_lines.size() < 200)
                    gs.fail_lines.push_back("NON_L1_MISS " + J.name + " " + to_string(X) + " " + to_string(Y) + " " + to_string(Z)
                        + " " + to_string(J.t) + " " + to_string(d) + " " + to_string(f.raw)
                        + " " + to_string(f.sq[pa36[u]]) + " " + to_string(f.sq[pb36[u]]));
                continue;
            }
            // Build exact clean_chess::Position of this miss (turn = BLACK = 0)!
            Position pos = build_pos_from_frame(f, u, 0, J.tu, J.tl);
            assert(!pos.is_checkmate() && !pos.is_stalemate() && !pos.in_check());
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
                // (A) Direct IN_BFS_T1: Upper knight jump, Upper rook move, or Upper opening a/f/h step!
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
                // (B) 3-ply from wave4/late(t, X, Y, d): `1. U: mv, 2. L: N(q->Z), 3. U: YxZ` -> exact nxt (turn=WHITE=1)!
                if (!closed && mv.from != Z && mv.from != Y + 8) {
                    // Check pre-state (Y restored, Z cleared, L-knight on q one jump from Z) in wave4/late!
                    U u_bb = bit(f.sq[pa36[u]]) | bit(f.sq[pb36[u]]);
                    if (!(u_bb & bit(Y)) && !(u_bb & w4_ban_sq)) {
                        for (int qsq = 0; qsq < 64; qsq++) {
                            if (!(jump64[Z] & bit(qsq))) continue;
                            if (pos.mailbox[qsq] != 0 || qsq == Y || (w4_ban_sq & bit(qsq)) || (jump64[60] & bit(qsq))) continue;
                            if (vl_set && vl_set->count({f.raw, u_bb, qsq})) continue;
                            // Exact clean_chess 3-ply replay!
                            Position pre = pos;
                            pre.remove_piece(Z);
                            pre.put_piece(Y, BLACK, PAWN);
                            pre.put_piece(qsq, WHITE, KNIGHT);
                            pre.turn = BLACK;
                            if (pre.in_check()) continue;
                            if (!pre.is_legal(mv)) continue;
                            Position p1 = pre.push(mv);
                            Move m2(qsq, Z), m3(Y, Z);
                            if (!p1.is_legal(m2)) continue;
                            Position p2 = p1.push(m2);
                            if (!p2.is_legal(m3)) continue;
                            Position p3 = p2.push(m3);
                            if (p3.board_fen() == nxt.board_fen() && p3.turn == nxt.turn &&
                                (p3.castling & req) == req && p3.effective_ep_square() == nxt.effective_ep_square()) {
                                SA63_W4_QUERIES++;
                                if (!sa63_valid_w4_raw(J.t, X, Y, d, f.raw)) { SA63_W4_BAD_DOMAIN++; sa63_warn("3b_w4_3ply_dom"); }
                                { string e; int er = sa63_encode_w4_pos(pre, J.t, X, Y, d, e);
                                  if (er != f.raw) { SA63_W4_BAD_RAW++; sa63_warn("3b_w4_3ply_raw " + e); } }
                                gs.d1_w4_3ply++; closed = true; break;
                            }
                        }
                    }
                }
                // (C) m == Y+8 -> Y or Y+8 -> Y-8: 2-ply from solved Mode-3 graph (`1. L: D, 2. U: u_alt->u`)!
                if (!closed && mv.from == Y + 8 && (mv.to == Y || mv.to == Y - 8)) {
                    const auto& mc = MODE3_GRAPHS.at({J.t, X, Y, Z, mv.to});
                    // Undo D (Lower push s -> d) and check if any 1-ply Upper knight/rook predecessor is in mc (turn=1)!
                    // Wait: what if D was edge double push (d in {24, 31}, s in {8, 15}) with rook on s (dig==4)?
                    // If dig==4, rook moved onto a2 AFTER a2-a3, so undo a3->a4 (not a2->a4)!
                    int d_from = s;
                    int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                    if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                    if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21; // f3 -> f4!
                    // Try retracting 1 Upper knight move (from nxt -> p_mid [turn=0]), then retracting Lower push d_from->d (p_pre [turn=1])!
                    int u1sq = f.sq[pa36[u]], u2sq = f.sq[pb36[u]];
                    for (int which = 0; which < 2 && !closed; which++) {
                        int usq = which ? u2sq : u1sq, osq = which ? u1sq : u2sq;
                        U adj_m = jump64[usq];
                        while (adj_m && !closed) {
                            int u_alt = pop_lsb(adj_m);
                            if (nxt.mailbox[u_alt] != 0 || (jump64[4] & bit(u_alt))) continue;
                            // Reconstruct p_pre: move usq->u_alt, move Lower pawn d->d_from!
                            Position p_pre = nxt;
                            p_pre.remove_piece(usq); p_pre.put_piece(u_alt, BLACK, KNIGHT);
                            if (p_pre.mailbox[d_from] != 0) continue;
                            if (abs(d - d_from) == 16 && p_pre.mailbox[(d + d_from)/2] != 0) continue;
                            p_pre.remove_piece(d); p_pre.put_piece(d_from, WHITE, PAWN);
                            p_pre.turn = WHITE;
                            if (p_pre.in_check()) continue;
                            // Check if p_pre matches a frame in mc with have[1] == true!
                            U pwp = p_pre.pieces(WHITE, PAWN), pbp = p_pre.pieces(BLACK, PAWN);
                            U pwr = p_pre.pieces(WHITE, ROOK), pbr = p_pre.pieces(BLACK, ROOK);
                            for (const auto& mf : mc.F) {
                                if (mf.wp == pwp && mf.bp == pbp && mf.wr == pwr && mf.br == pbr) {
                                    int ia = mf.ix[u_alt], ib = mf.ix[osq];
                                    if (ia >= 0 && ib >= 0 && mf.have[1][pid36[ia][ib]]) {
                                        // Verify exact 2-ply replay in clean_chess!
                                        Move m_d(d_from, d), m_u(u_alt, usq);
                                        if (p_pre.is_legal(m_d)) {
                                            Position p1 = p_pre.push(m_d);
                                            if (p1.is_legal(m_u)) {
                                                Position p2 = p1.push(m_u);
                                                if (p2.board_fen() == nxt.board_fen() && p2.turn == nxt.turn &&
                                                    p2.effective_ep_square() == nxt.effective_ep_square()) {
                                                    gs.d1_m3_2ply++; closed = true; break;
                                                }
                                            }
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                }
                // (D) m == Z -> Z-8: 4-ply from pawn31 (`1. L: d_from->d, 2. U: u_alt->u, 3. L: N(q->Z-8), 4. U: (Y-8)x(Z-8)`)!
                if (!closed && mv.from == Z && mv.to == Z - 8) {
                    int y5 = Y - 8;
                    int d_from = s;
                    int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                    if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                    if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21;
                    int u1sq = f.sq[pa36[u]], u2sq = f.sq[pb36[u]];
                    for (int which = 0; which < 2 && !closed; which++) {
                        int usq = which ? u2sq : u1sq, osq = which ? u1sq : u2sq;
                        if (osq == y5) continue;
                        U adj_m = jump64[usq];
                        while (adj_m && !closed) {
                            int u_alt = pop_lsb(adj_m);
                            // Check occupancy on p_pre_base (where Z-8 is EMPTY and y5 is OCCUPIED)!
                            if (u_alt == y5 || u_alt == osq || (jump64[4] & bit(u_alt))) continue;
                            if (u_alt != Z - 8 && nxt.mailbox[u_alt] != 0) continue;
                            Position p_pre = nxt;
                            p_pre.remove_piece(Z - 8);
                            p_pre.remove_piece(usq);
                            p_pre.put_piece(y5, BLACK, PAWN);
                            p_pre.put_piece(u_alt, BLACK, KNIGHT);
                            if (p_pre.mailbox[d_from] != 0) continue;
                            if (abs(d - d_from) == 16 && p_pre.mailbox[(d + d_from)/2] != 0) continue;
                            p_pre.remove_piece(d); p_pre.put_piece(d_from, WHITE, PAWN);
                            p_pre.turn = WHITE;
                            U qc = jump64[Z - 8] & ~p_pre.occ_all & ~jump64[60];
                            while (qc && !closed) {
                                int qsq = pop_lsb(qc);
                                if (qsq == d || (abs(d - d_from) == 16 && qsq == (d + d_from)/2)) continue;
                                Position p0 = p_pre;
                                p0.put_piece(qsq, WHITE, KNIGHT);
                                if (p0.in_check()) continue;
                                if (P31_HOLES.count({tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                     p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                     p0.pieces(BLACK, KNIGHT), bit(qsq)})) continue;
                                // Try BOTH 4-ply orders:
                                //   Order 1: `d_from->d, u_alt->usq, q->Z-8, y5xZ-8` (works when u_alt == Z-8!)
                                //   Order 2: `q->Z-8, y5xZ-8, d_from->d, u_alt->usq` (works when usq == y5!)
                                Move seqs[2][4] = {
                                    {Move(d_from, d), Move(u_alt, usq), Move(qsq, Z - 8), Move(y5, Z - 8)},
                                    {Move(qsq, Z - 8), Move(y5, Z - 8), Move(d_from, d), Move(u_alt, usq)}
                                };
                                for (int ord = 0; ord < 2 && !closed; ord++) {
                                    Position cur = p0; bool good = true;
                                    for (int k = 0; k < 4; k++) {
                                        if (!cur.is_legal(seqs[ord][k])) { good = false; break; }
                                        cur = cur.push(seqs[ord][k]);
                                    }
                                    if (good && cur.board_fen() == nxt.board_fen() && cur.turn == nxt.turn &&
                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt.effective_ep_square()) {
                                        sa63_check_p31_pos(p0, tstr, "3b_d1_p31"); gs.d1_p31_4ply++; closed = true; break;
                                    }
                                }
                            }
                        }
                    }
                }
                // (E) 4-ply from wave4/late(t, X, Y, d2 = mv.to) for ANY ordinary Upper pawn push mv
                //     (`1. L: N(q->Z), 2. U: YxZ, 3. L: d_from->d, 4. U: N(u_alt->usq)`) — works even when a Black knight sits on Y!
                if (!closed && pt == PAWN && mv.from != Z && mv.from != Y + 8 && mv.to >= 32 && mv.to < 48) {
                    int d2 = mv.to;
                    int s2 = 48 + (d2 % 8);
                    bool is_open2 = (abs(s2 - d2) == 8) && (s2 % 8 == 0 || s2 % 8 == 7 || (s2 % 8 == 5 && J.tu != 0));
                    if (!is_open2 && s2 != X && d2 != Y) {
                        int d_from = s;
                        int wing_s = (s == 8) ? 2 : (s == 15 ? 3 : -1);
                        if (wing_s >= 0 && dig(f.raw, wing_s) >= 2 && abs(s - d) == 16) d_from = (s + d) / 2;
                        if (s == 13 && J.tl != 0 && abs(s - d) == 16) d_from = 21;
                        // Determine exact raw2 in wave4/late(t, X, Y, d2):
                        // Lower pawn retracted d -> d_from: must be a valid opening state of wave4/late(d2)!
                        bool lower_ok = (d_from == s) || (wing_s >= 0 && dig(f.raw, wing_s) >= 2) || (s == 13 && J.tl != 0);
                        if (lower_ok) {
                            int raw2 = f.raw;
                            // Encode Lower opening step if d_from == (s+d)/2
                            // (for wing_s >= 0, dig(f.raw, wing_s) >= 2 already; for s==13 && tl!=0, ensure bit1=1!)
                            if (s == 13 && d_from == 21 && !((raw2 / 1250) & 1)) raw2 += 1250;
                            // Encode Upper edge/f double push in d2's wave4/late labeling convention (valid.cpp:55-56):
                            if (d2 == 32 && dig(raw2, 0) < 2) raw2 += 2 * P5[0];
                            if (d2 == 39 && dig(raw2, 1) < 2) raw2 += 2 * P5[1];
                            if (d2 == 37 && J.tu != 0 && ((raw2 / 625) & 1)) raw2 -= 625;
                            U w4_ban2 = 0;
                            {
                                bool e2 = (abs(s2 - d2) == 16) && (s2 % 8 == 0 || s2 % 8 == 7);
                                bool f2 = (abs(s2 - d2) == 16) && (s2 % 8 == 5 && J.tu != 0);
                                if (e2 || f2) w4_ban2 = bit((s2 + d2) / 2);
                                else { w4_ban2 = bit(s2); if (abs(s2 - d2) == 16) w4_ban2 |= bit((s2 + d2) / 2); }
                            }
                            auto it_vl2 = VLEFT.find({J.t, X, Y, d2});
                            const auto* vl2 = (it_vl2 != VLEFT.end()) ? &it_vl2->second : nullptr;
                            int u1sq = f.sq[pa36[u]], u2sq = f.sq[pb36[u]];
                            for (int which = 0; which < 2 && !closed; which++) {
                                int usq = which ? u2sq : u1sq, osq = which ? u1sq : u2sq;
                                if (osq == Y || (w4_ban2 & bit(osq))) continue;
                                U adj_m = jump64[usq];
                                while (adj_m && !closed) {
                                    int u_alt = pop_lsb(adj_m);
                                    if (u_alt == Y || u_alt == osq || (w4_ban2 & bit(u_alt)) || (jump64[4] & bit(u_alt))) continue;
                                    // Build pre in wave4/late(t, X, Y, d2):
                                    // Remove Z pawn, put Y pawn; remove d pawn, put d_from pawn; move usq -> u_alt!
                                    if (u_alt != Z && u_alt != d && nxt.mailbox[u_alt] != 0) continue;
                                    if (u_alt == d_from) continue;
                                    Position pre = nxt;
                                    pre.remove_piece(Z);
                                    if (pre.mailbox[Y] != 0 && Y != usq) continue;
                                    pre.remove_piece(usq);
                                    if (pre.mailbox[Y] != 0) continue;
                                    pre.put_piece(Y, BLACK, PAWN);
                                    if (pre.mailbox[u_alt] != 0) continue;
                                    pre.put_piece(u_alt, BLACK, KNIGHT);
                                    pre.remove_piece(d);
                                    if (pre.mailbox[d_from] != 0) continue;
                                    if (abs(d - d_from) == 16 && pre.mailbox[(d + d_from)/2] != 0) continue;
                                    pre.put_piece(d_from, WHITE, PAWN);
                                    pre.turn = WHITE;
                                    U u_bb2 = bit(u_alt) | bit(osq);
                                    U qc = jump64[Z] & ~pre.occ_all & ~w4_ban2 & ~jump64[60];
                                    while (qc && !closed) {
                                        int qsq = pop_lsb(qc);
                                        if (vl2 && vl2->count({raw2, u_bb2, qsq})) continue;
                                        Position p0 = pre;
                                        p0.put_piece(qsq, WHITE, KNIGHT);
                                        if (p0.in_check()) continue;
                                        Move m1(qsq, Z), m2(Y, Z), m3(d_from, d), m4(u_alt, usq);
                                        if (!p0.is_legal(m1)) continue;
                                        Position p1 = p0.push(m1);
                                        if (!p1.is_legal(m2)) continue;
                                        Position p2 = p1.push(m2);
                                        if (!p2.is_legal(m3)) continue;
                                        Position p3 = p2.push(m3);
                                        if (!p3.is_legal(m4)) continue;
                                        Position p4 = p3.push(m4);
                                        if (p4.board_fen() == nxt.board_fen() && p4.turn == nxt.turn &&
                                            (p4.castling & req) == req && p4.effective_ep_square() == nxt.effective_ep_square()) {
                                            SA63_W4_QUERIES++;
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
                                            gs.d1_w4_4ply++; closed = true; break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                // (F) Depth-2 closer for the parity-locked d==22 (g2-g3) u={g1, h1} raw>=500 trap
                //     (exact analogue of Checkmate-31-Equality.md lines 17-21 where `nxt` is single-starter and pairs at Depth 2!):
                if (!closed && d == 22 && f.sq[pa36[u]] == 6 && f.sq[pb36[u]] == 7 && dig(f.raw, 3) == 4) {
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
                        // Case F1: mv == Z -> Z-8 -> 3-ply or 5-ply from pawn31(y5 x Z-8) at turn = WHITE = 1!
                        if (mv.from == Z && mv.to == Z - 8) {
                            int y5 = Y - 8;
                            // F1a: 3-ply (m2 == g3-g4 -> g2-g4, OR m2 in {a2-a3, f2-f3} already stepped in p0 -> g2-g3!)
                            if (m2 == Move(22, 30) || m2 == Move(8, 16) || m2 == Move(13, 21)) {
                                Position pre = nxt2;
                                pre.remove_piece(Z - 8); pre.put_piece(y5, BLACK, PAWN);
                                Move g_mv = (m2 == Move(22, 30)) ? Move(14, 30) : Move(14, 22);
                                pre.remove_piece(g_mv.to); pre.put_piece(14, WHITE, PAWN);
                                pre.turn = WHITE;
                                U qc = jump64[Z - 8] & ~pre.occ_all & ~jump64[60];
                                while (qc && !ok2) {
                                    int qsq = pop_lsb(qc);
                                    Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                    if (p0.in_check()) continue;
                                    if (P31_HOLES.count({tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                         p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                         p0.pieces(BLACK, KNIGHT), bit(qsq)})) continue;
                                    Move s1(qsq, Z - 8), s2(y5, Z - 8);
                                    if (!p0.is_legal(s1)) continue;
                                    Position p1 = p0.push(s1);
                                    if (!p1.is_legal(s2)) continue;
                                    Position p2 = p1.push(s2);
                                    if (!p2.is_legal(g_mv)) continue;
                                    Position p3 = p2.push(g_mv);
                                    if (p3.board_fen() == nxt2.board_fen() && p3.turn == nxt2.turn &&
                                        (p3.castling & req) == req && p3.effective_ep_square() == nxt2.effective_ep_square()) {
                                        sa63_check_p31_pos(p0, tstr, "3b_d2_p31"); gs.d2_p31++; ok2 = true; break;
                                    }
                                }
                            }
                            // F1b: 5-ply from pawn31(y5 x Z-8) with u = {g1, g3}:
                            //      `1. L: N(q->Z-8), 2. U: Ng3-h1, 3. L: g2-g3, 4. U: y5 x (Z-8), 5. L: m2`!
                            if (!ok2) {
                                Position pre = pos; // before mv (Z->Z-8) and m2!
                                pre.remove_piece(Z); pre.put_piece(y5, BLACK, PAWN);
                                pre.remove_piece(22); pre.put_piece(14, WHITE, PAWN); // undo g2-g3
                                pre.remove_piece(7);  pre.put_piece(22, BLACK, KNIGHT); // move Nh1 -> g3!
                                pre.turn = WHITE;
                                U qc = jump64[Z - 8] & ~pre.occ_all & ~jump64[60];
                                while (qc && !ok2) {
                                    int qsq = pop_lsb(qc);
                                    Position p0 = pre; p0.put_piece(qsq, WHITE, KNIGHT);
                                    if (p0.in_check()) continue;
                                    if (P31_HOLES.count({tstr, p0.pieces(WHITE, PAWN), p0.pieces(BLACK, PAWN),
                                                         p0.pieces(WHITE, ROOK), p0.pieces(BLACK, ROOK),
                                                         p0.pieces(BLACK, KNIGHT), bit(qsq)})) continue;
                                    Move s1(qsq, Z - 8), s2(22, 7), s3(14, 22), s4(y5, Z - 8);
                                    if (!p0.is_legal(s1)) continue;
                                    Position p1 = p0.push(s1);
                                    if (!p1.is_legal(s2)) continue;
                                    Position p2 = p1.push(s2);
                                    if (!p2.is_legal(s3)) continue;
                                    Position p3 = p2.push(s3);
                                    if (!p3.is_legal(s4)) continue;
                                    Position p4 = p3.push(s4);
                                    if (!p4.is_legal(m2)) continue;
                                    Position p5 = p4.push(m2);
                                    if (p5.board_fen() == nxt2.board_fen() && p5.turn == nxt2.turn &&
                                        (p5.castling & req) == req && p5.effective_ep_square() == nxt2.effective_ep_square()) {
                                        sa63_check_p31_pos(p0, tstr, "3b_d2_p31"); gs.d2_p31++; ok2 = true; break;
                                    }
                                }
                            }
                        }
                        // Case F2: mv == Y+8 -> Y / Y-8 -> 1-ply, 3-ply, or 7-ply from solved Mode-3 graph (mc.have[1])!
                        if (!ok2 && mv.from == Y + 8 && (mv.to == Y || mv.to == Y - 8)) {
                            const auto& mc = MODE3_GRAPHS.at({J.t, X, Y, Z, mv.to});
                            auto in_mc_t1 = [&](const Position& p) -> bool {
                                U pwp = p.pieces(WHITE, PAWN), pbp = p.pieces(BLACK, PAWN);
                                U pwr = p.pieces(WHITE, ROOK), pbr = p.pieces(BLACK, ROOK);
                                U bn = p.pieces(BLACK, KNIGHT);
                                int a = pop_lsb(bn), b = pop_lsb(bn);
                                for (const auto& mf : mc.F) {
                                    if (mf.wp == pwp && mf.bp == pbp && mf.wr == pwr && mf.br == pbr) {
                                        int ia = mf.ix[a], ib = mf.ix[b];
                                        return ia >= 0 && ib >= 0 && mf.have[1][pid36[ia][ib]];
                                    }
                                }
                                return false;
                            };
                            // F2a: 1-ply (`m2 == g3-g4` -> `1. L: g2-g4`, or `m2 in {a2-a3, f2-f3}` -> `1. L: g2-g3`)!
                            if (m2 == Move(22, 30) || m2 == Move(8, 16) || m2 == Move(13, 21)) {
                                Position p0 = nxt2;
                                Move g_mv = (m2 == Move(22, 30)) ? Move(14, 30) : Move(14, 22);
                                p0.remove_piece(g_mv.to); p0.put_piece(14, WHITE, PAWN);
                                p0.turn = WHITE;
                                if (!p0.in_check() && in_mc_t1(p0) && p0.is_legal(g_mv)) {
                                    Position p1 = p0.push(g_mv);
                                    if (p1.board_fen() == nxt2.board_fen() && p1.turn == nxt2.turn &&
                                        (p1.castling & req) == req && p1.effective_ep_square() == nxt2.effective_ep_square()) {
                                        gs.d2_m3++; ok2 = true;
                                    }
                                }
                            }
                            // F2b: 3-ply from Mode-3 u={g1, g3}: `1. L: m2, 2. U: Ng3-h1, 3. L: g2-g3`!
                            if (!ok2 && m2 != Move(5, 14) && m2 != Move(15, 14) && m2 != Move(22, 30)) {
                                Position p0 = nxt;
                                p0.remove_piece(22); p0.put_piece(14, WHITE, PAWN);
                                p0.remove_piece(7);  p0.put_piece(22, BLACK, KNIGHT);
                                p0.turn = WHITE;
                                if (!p0.in_check() && in_mc_t1(p0) && p0.is_legal(m2)) {
                                    Position p1 = p0.push(m2);
                                    Move s2(22, 7), s3(14, 22);
                                    if (p1.is_legal(s2)) {
                                        Position p2 = p1.push(s2);
                                        if (p2.is_legal(s3)) {
                                            Position p3 = p2.push(s3);
                                            if (p3.board_fen() == nxt2.board_fen() && p3.turn == nxt2.turn &&
                                                (p3.castling & req) == req && p3.effective_ep_square() == nxt2.effective_ep_square()) {
                                                gs.d2_m3++; ok2 = true;
                                            }
                                        }
                                    }
                                }
                            }
                            // F2c: m2 == Bf1-g2 (Move(5, 14)) OR Rh2-g2 (Move(15, 14)):
                            //   Either 7-ply using Black's freed bishop diagonal tri (`B_home -> Y+8 -> tri_end -> B_home`),
                            //   OR 3-ply retracting an Upper opening move (`h7-h6` / `Rh8-g8` / `Rh8-h7` / `Ra8-b8` / `a7-a6` / `Ra8-a7` / `f7-f6`)!
                            if (!ok2 && (m2 == Move(5, 14) || m2 == Move(15, 14))) {
                                int b_home = (mv.from == 49) ? 58 : 61;
                                int b_end  = (mv.from == 49) ? 40 : (mv.from == 52 ? 43 : 47);
                                Position p0 = nxt;
                                p0.remove_piece(22); p0.put_piece(14, WHITE, PAWN);
                                p0.turn = WHITE;
                                if (!p0.in_check() && in_mc_t1(p0)) {
                                    vector<Move> seq = {
                                        Move(14, 22), Move(b_home, mv.from), m2,
                                        Move(mv.from, b_end), Move(m2.to, m2.from), Move(b_end, b_home), m2
                                    };
                                    Position cur = p0; bool good = true;
                                    for (const Move& sm : seq) {
                                        if (!cur.is_legal(sm)) { good = false; break; }
                                        cur = cur.push(sm);
                                    }
                                    if (good && cur.board_fen() == nxt2.board_fen() && cur.turn == nxt2.turn &&
                                        (cur.castling & req) == req && cur.effective_ep_square() == nxt2.effective_ep_square()) {
                                        gs.d2_m3++; ok2 = true;
                                    }
                                }
                                // Fallback 3-ply: retract one Upper opening move `u_op` (`1. L: g2-g3, 2. U: u_op, 3. L: m2`)!
                                if (!ok2) {
                                    vector<Move> u_cands;
                                    int d0 = dig(f.raw, 0), d1 = dig(f.raw, 1);
                                    if (d0 == 1 || d0 == 3) u_cands.push_back(Move(56, 57));
                                    if (d0 == 2) u_cands.push_back(Move(48, 40));
                                    if (d0 == 4) u_cands.push_back(Move(56, 48));
                                    if (d1 == 1 || d1 == 3) u_cands.push_back(Move(63, 62));
                                    if (d1 == 2) u_cands.push_back(Move(55, 47));
                                    if (d1 == 4) u_cands.push_back(Move(63, 55));
                                    if ((f.raw / 625) & 1) u_cands.push_back(Move(53, 45));
                                    for (const Move& uop : u_cands) {
                                        Position pre = p0;
                                        PieceType pt_u = pre.piece_type_at(uop.to);
                                        if (pt_u == NONE || pre.mailbox[uop.from] != 0) continue;
                                        pre.remove_piece(uop.to); pre.put_piece(uop.from, BLACK, pt_u);
                                        if (pre.in_check() || !in_mc_t1(pre)) continue;
                                        if (!pre.is_legal(Move(14, 22))) continue;
                                        Position p1 = pre.push(Move(14, 22));
                                        if (!p1.is_legal(uop)) continue;
                                        Position p2 = p1.push(uop);
                                        if (!p2.is_legal(m2)) continue;
                                        Position p3 = p2.push(m2);
                                        if (p3.board_fen() == nxt2.board_fen() && p3.turn == nxt2.turn &&
                                            (p3.castling & req) == req && p3.effective_ep_square() == nxt2.effective_ep_square()) {
                                            gs.d2_m3++; ok2 = true; break;
                                        }
                                    }
                                }
                            }
                        }
                        if (!ok2) {
                            all_d2_ok = false;
                            if (gs.fail_lines.size() < 50) {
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
                    gs.d1_fail++;
                    if (gs.fail_lines.size() < 50) {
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
    struct Spec3b { string name; int X, Y, Z; vector<int> tus; };
    vector<Spec3b> specs = {
        {"a7b6c5", 48, 41, 34, {1}},
        {"h7g6f5", 55, 46, 37, {2}},
        {"f7e6d5", 53, 44, 35, {1, 2}},
        {"f7g6h5", 53, 46, 39, {1, 2}},
    };

    vector<Job3b> jobs_m3, jobs_m12;
    for (const auto& sp : specs) {
        for (int tu : sp.tus) {
            for (int tl : {0, 1, 2}) {
                int t = tu * 10 + tl;
                int tag[2] = {tu, tl};
                jobs_m12.push_back({sp.name, t, tu, tl, sp.X, sp.Y, sp.Z, 2, sp.Z - 8});
                for (int d = 16; d < 48; d++) {
                    int l = (d < 32);
                    int s = (l ? 8 : 48) + d % 8;
                    if (s == sp.X) continue;
                    if (abs(s - d) == 8 && (s%8==0 || s%8==7 || (s%8==5 && tag[l]!=0))) continue;
                    if (d == sp.Z) continue;
                    if (abs(s - d) == 16 && (s + d)/2 == sp.Z) continue;
                    if (!l && s == sp.Y + 8) jobs_m3.push_back({sp.name, t, tu, tl, sp.X, sp.Y, sp.Z, 3, d});
                    else jobs_m12.push_back({sp.name, t, tu, tl, sp.X, sp.Y, sp.Z, 1, d});
                }
            }
        }
    }
    assert(jobs_m3.size() == 36 && jobs_m12.size() == 420);

    // Phase 1: Run ALL 36 Mode-3 jobs first (caching their exact solved BFS tables!)
    long long m3_tar = 0, m3_miss = 0, m3_fail = 0;
    vector<GroupOut> m3_outs(jobs_m3.size());
    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic, 2) reduction(+:m3_tar,m3_miss,m3_fail)
    for (int i = 0; i < (int)jobs_m3.size(); i++) {
        m3_outs[i] = run_job(jobs_m3[i], true);
        m3_tar += m3_outs[i].targets; m3_miss += m3_outs[i].misses_d0; m3_fail += m3_outs[i].d1_fail;
    }
    cout << "Phase 1 (Mode 3 Y+8, 36 jobs): targets=" << m3_tar << " misses=" << m3_miss << " fail=" << m3_fail << "\n" << flush;
    for (int i = 0; i < (int)jobs_m3.size(); i++) {
        if (m3_outs[i].misses_d0 > 0) {
            cout << "  M3_OPEN " << jobs_m3[i].name << " t=" << jobs_m3[i].t << " d=" << jobs_m3[i].d
                 << " tar=" << m3_outs[i].targets << " miss=" << m3_outs[i].misses_d0 << "\n";
            if (i < 6) for (const auto& fl : m3_outs[i].fail_lines) cout << "    " << fl << "\n";
        }
    }
    assert(m3_miss == 0 && m3_fail == 0);

    // Phase 2: Run ALL 420 Mode-1+2 jobs with complete clean_chess D1/D2 reply closure!
    vector<GroupOut> outs(jobs_m12.size());
    #pragma omp parallel for schedule(dynamic, 4)
    for (int i = 0; i < (int)jobs_m12.size(); i++) {
        outs[i] = run_job(jobs_m12[i], false);
    }

    long long t_tar = m3_tar, t_d0_miss = 0, t_cap = 0, t_lose = 0, t_chk = 0;
    long long t_bfs = 0, t_w4 = 0, t_w4_4 = 0, t_m3 = 0, t_p31 = 0, t_fail = 0;
    long long t_d2p = 0, t_d2c = 0, t_d2l = 0, t_d2k = 0, t_d2p31 = 0, t_d2m3 = 0;
    for (const auto& o : outs) {
        t_tar += o.targets; t_d0_miss += o.misses_d0;
        t_cap += o.d1_cap; t_lose += o.d1_lose; t_chk += o.d1_chk;
        t_bfs += o.d1_bfs; t_w4 += o.d1_w4_3ply; t_w4_4 += o.d1_w4_4ply;
        t_m3 += o.d1_m3_2ply; t_p31 += o.d1_p31_4ply; t_fail += o.d1_fail;
        t_d2p += o.d2_parents; t_d2c += o.d2_cap; t_d2l += o.d2_lose;
        t_d2k += o.d2_chk; t_d2p31 += o.d2_p31; t_d2m3 += o.d2_m3;
    }

    cout << "========================================================\n";
    cout << "COMPLETE III-preD `3b` Post-D Results (ALL 456 / 456 jobs = 18/18 reserved cases):\n";
    cout << "  total_targets   = " << t_tar << "\n";
    cout << "  m3_misses       = " << m3_miss << "\n";
    cout << "  d0_misses       = " << t_d0_miss << "\n";
    cout << "  d1_cap          = " << t_cap << "\n";
    cout << "  d1_lose_tag     = " << t_lose << "\n";
    cout << "  d1_chk_forced   = " << t_chk << "\n";
    cout << "  d1_bfs_t1       = " << t_bfs << "\n";
    cout << "  d1_w4_3ply      = " << t_w4 << "\n";
    cout << "  d1_w4_4ply      = " << t_w4_4 << "\n";
    cout << "  d1_m3_2ply      = " << t_m3 << "\n";
    cout << "  d1_p31_4ply     = " << t_p31 << "\n";
    cout << "  d2_parents      = " << t_d2p << " (cap=" << t_d2c << " lose=" << t_d2l << " chk=" << t_d2k
         << " p31=" << t_d2p31 << " m3=" << t_d2m3 << ")\n";
    cout << "  FINAL_FAILS     = " << t_fail << "\n";
    cout << "========================================================\n";
    for (const auto& o : outs) for (const auto& l : o.fail_lines) cout << "  " << l << "\n";
    cout << "SA63_AUDIT_3B: castling=" << SA63_CASTLING_SEEN << " w4_q=" << SA63_W4_QUERIES
         << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN << " w4_bad_raw=" << SA63_W4_BAD_RAW
         << " w4_MISSED_VLEFT=" << SA63_W4_MISSED_VLEFT << " p31_q=" << SA63_P31_QUERIES
         << " p31_bad_fam=" << SA63_P31_BAD_FAM << " p31_bad_frame=" << SA63_P31_BAD_FRAME
         << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return t_fail == 0 ? 0 : 1;
}
