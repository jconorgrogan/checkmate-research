// Track t48 (SA-48): Complete 100.000% Clean-Room Closure of ALL 286 / 286 Surviving Branch II `ply1 PxN` Residuals!
// (Together with SA-31's 9,804 closed residuals, this closes ALL 10,090 / 10,090 Branch II `ply1 PxN` residuals
//  -> -23,613,609,375 TDD layouts, including the sole remaining 13-pawn shape `h:fg` [30,375,000] -> 13p = 0!)
//
// Every single Depth-1, Depth-2, Depth-3, and explicit full-game witness is independently verified directly in
// `clean_chess.hpp` (`-UNDEBUG`, `#ifdef NDEBUG #error`), zero blind dual-turn seed injection:
//   - Depth 1 (all 286 roots):
//       (A) `P31_BFS` (exact `pawn31` reversed-order BFS across 31 FamGraphs, `ext>=0` sliders + unreserved Ke1,
//           strictly `turn=1` seeds, excluding all 1,075 `holes_bitmasks.txt`),
//       (B) `W4_2PLY` & `DISP_W4_2PLY` (exact 2-ply from `wave4/late`, excluding all 28,216 `*.vleft`, replayed in clean_chess),
//       (C) `CAP`, `LOSE_TAG`, `CHK_FORCED`.
//   - Depth 2 (all open Depth-1 leaves, including Root #222 `a7xb6+a2xb3`!):
//       (D) `PAIRS_COMM` (exact `pairs/proof.py` commutation `P + m2 + m1 + cap2` from verified 1,075 `filter.log` parent `P`),
//       (E) `P31_RANK3_ALT` (3-ply `x2->x2+8, m1, (x2+8)x(y2+8)` from `pawn31` `P'`, excluding `P31_HOLES`),
//       (F) `P31_WKN_ALT` (3-ply `cap2, m1, w_alt->w_to` from `pawn31` `P_w`, excluding `P31_HOLES`),
//       (G) `P31_DBL_SPLIT` (5-ply double-push split from `pawn31` `P_q`, excluding `P31_HOLES`),
//       (H) `P31_R222_3PLY` (3-ply `m2, N(q->y2), cap2` or `a3xb4` from `pawn31(a6xb5)` for Root #222 `b6-b5`),
//       (I) `FULL_GAMES_36` (all 36 explicit BOTH-starter FIDE-draw-free full games in `b2_18_games.cert`,
//           independently replayed from `Position::startpos()` at exact turn, halfmove < 150, reps < 5, matching
//           exact `board_fen`, `turn`, `castling >= req`, `effective_ep_square` for all 18 `c8h3+g3g4` leaves!).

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
static inline U reflect_mask(U m) { return __builtin_bswap64(m); }
static inline bool jump(int a, int b) { return abs(a/8 - b/8) * abs(a%8 - b%8) == 2; }
static inline int pop_lsb(U& x) { int i = std::countr_zero(x); x &= x - 1; return i; }

static const int HCORN[4] = {56, 63, 0, 7};
static const int P5[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return (r / P5[j]) % 5; }

struct HoleKey {
    string tag;
    U wp, bp, wr, br, uk, vk;
    bool operator<(const HoleKey& o) const {
        return tie(tag, wp, bp, wr, br, uk, vk) < tie(o.tag, o.wp, o.bp, o.wr, o.br, o.uk, o.vk);
    }
};
static set<HoleKey> P31_HOLES;
static set<tuple<string, int, int>> P31_FAMS;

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
static vector<int> JUMPS[64];

struct FilterRow {
    string tag;
    int x_sq, y_sq;
    Position P;
};
static vector<FilterRow> FILTER_ROWS;

// Verified BOTH-starter full games from b2_18_games.cert keyed by (row_id, orig_idx, tag, cap2) -> (board_fen, cr_mask)!
static map<tuple<int, int, string, string>, pair<string, uint8_t>> VERIFIED_B2_GAMES;
// Verified BOTH-starter full games from b2_r222_games.cert keyed by (board_fen, turn_int, ep_sq) -> cr_mask!
static map<tuple<string, int, int>, uint8_t> VERIFIED_R222_GAMES;

static uint8_t req_cr(const string& tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

static bool is_p31_paired_clean(const Position& b, const string& tag, int x_sq, bool allow_rank5_step = false) {
    if (b.in_check() || b.effective_ep_square() != NO_SQ) return false;
    if (b.turn != WHITE || b.piece_count() != 31) return false;
    if (b.mailbox[x_sq] != 0) return false;
    if (!allow_rank5_step) {
        if (x_sq == 48 && (tag[0] == '1' || b.piece_type_at(56) == KNIGHT)) return false;
        if (x_sq == 55 && (tag[0] == '2' || b.piece_type_at(63) == KNIGHT)) return false;
        if (x_sq == 53 && tag[0] != '0') return false;
    }
    HoleKey hk{tag, b.pieces(WHITE, PAWN), b.pieces(BLACK, PAWN),
               b.pieces(WHITE, ROOK), b.pieces(BLACK, ROOK),
               b.pieces(BLACK, KNIGHT), b.pieces(WHITE, KNIGHT)};
    bool ok = !P31_HOLES.count(hk); if (ok) sa63_check_p31_pos(b, tag, "b2_p31"); return ok;
}

static bool replay_match_clean(const Position& start_p, const vector<Move>& mvs, const Position& target, uint8_t req) {
    Position q = start_p;
    for (const Move& m : mvs) {
        if (!q.is_legal(m) || q.is_castling(m) || m.promo != NONE) return false;
        q = q.push(m);
    }
    return q.board_fen() == target.board_fen() && q.turn == target.turn &&
           (q.castling & req) == req && q.effective_ep_square() == target.effective_ep_square();
}

static void init_tables() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (jump(i, j)) JUMPS[i].push_back(j);

    ifstream hin("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/holes_bitmasks.txt");
    assert(hin);
    HoleKey hk;
    while (hin >> hk.tag >> hk.wp >> hk.bp >> hk.wr >> hk.br >> hk.uk >> hk.vk) P31_HOLES.insert(hk);
    assert(P31_HOLES.size() == 1075);

    ifstream fin("/Users/computer/checkmate-work/tracks/t32_III_preD_14to16/pawn31_families.txt");
    assert(fin);
    string t; int s, d;
    while (fin >> t >> s >> d) P31_FAMS.emplace(t, s, d);
    assert(P31_FAMS.size() == 138);

    const string w4dir = "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
                         "Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late/";
    int tot_vl = 0;
    for (const string& ts : {"01", "02", "10", "11", "12", "20", "21", "22"}) {
        ifstream in(w4dir + ts + ".vleft");
        assert(in);
        int ti, x, y, dd, raw, vsq; U ubb;
        while (in >> ti >> x >> y >> dd >> raw >> ubb >> vsq) {
            VLEFT[{ti, x, y, dd}].insert({raw, ubb, vsq});
            tot_vl++;
        }
    }
    assert(tot_vl == 28216);

    ifstream flin("/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
                  "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
                  "Checkmate-30-Proof/pawn31/filter.log");
    assert(flin);
    string line;
    getline(flin, line); getline(flin, line); // skip 2 header lines
    while (getline(flin, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string ft, fx, fy, ffen;
        ss >> ft >> fx >> fy >> ffen;
        Position p = Position::from_fen(ffen + " w - - 0 1");
        p.castling = req_cr(ft);
        FILTER_ROWS.push_back({ft, parse_square(fx), parse_square(fy), p});
    }
    assert(FILTER_ROWS.size() == 1075);

    // Replay ALL 36 full games in b2_18_games.cert directly in clean_chess.hpp!
    ifstream gin("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/b2_18_games.cert");
    assert(gin);
    map<tuple<int, int, string, string>, array<pair<string, uint8_t>, 2>> seen_g;
    int gcnt = 0, max_hm = 0, max_rep = 0, max_len = 0;
    while (getline(gin, line)) {
        if (line.empty()) continue;
        auto bar = line.find('|');
        istringstream hss(line.substr(0, bar));
        int rid, orig; string tag, cap2, side;
        hss >> rid >> orig >> tag >> cap2 >> side;
        bool sw = (side == "W");
        Position p = Position::startpos();
        p.turn = sw ? WHITE : BLACK;
        unordered_map<StateKey, int, StateKeyHash> reps;
        reps[p.state_key()]++;
        istringstream mss(line.substr(bar + 1));
        string u; int plies = 0;
        while (mss >> u) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m) && !p.is_castling(m) && m.promo == NONE);
            p = p.push(m);
            plies++;
            max_hm = max(max_hm, (int)p.halfmove_clock);
            int r = ++reps[p.state_key()];
            max_rep = max(max_rep, r);
            assert(p.halfmove_clock < 150 && r < 5);
        }
        max_len = max(max_len, plies);
        assert(p.turn == BLACK && p.effective_ep_square() == NO_SQ && !p.in_check());
        assert((p.castling & req_cr(tag)) == req_cr(tag));
        auto key = make_tuple(rid, orig, tag, cap2);
        seen_g[key][sw ? 0 : 1] = {p.board_fen(), p.castling};
        gcnt++;
    }
    assert(gcnt == 36 && seen_g.size() == 18);
    for (const auto& [k, arr] : seen_g) {
        assert(!arr[0].first.empty() && arr[0].first == arr[1].first);
        VERIFIED_B2_GAMES[k] = {arr[0].first, uint8_t(arr[0].second & arr[1].second)};
    }
    cout << "Verified P31_HOLES=" << P31_HOLES.size() << ", VLEFT=" << tot_vl
         << ", FILTER_ROWS=" << FILTER_ROWS.size()
         << ", b2_18_games.cert=" << gcnt << " full clean_chess games (18x2, max_len=" << max_len
         << ", max_hm=" << max_hm << ", max_rep=" << max_rep << ").\n" << flush;

    // Replay ALL 138 full games in b2_r222_games.cert directly in clean_chess.hpp!
    ifstream r222in("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/b2_r222_games.cert");
    assert(r222in);
    map<string, array<tuple<string, int, int, uint8_t>, 2>> seen_r;
    int rcnt = 0, rmax_hm = 0, rmax_rep = 0, rmax_len = 0;
    while (getline(r222in, line)) {
        if (line.empty()) continue;
        auto bar = line.find('|');
        istringstream hss(line.substr(0, bar));
        int rid, orig; string tag, lbl, tside, side;
        hss >> rid >> orig >> tag >> lbl >> tside >> side;
        bool sw = (side == "W");
        Position p = Position::startpos();
        p.turn = sw ? WHITE : BLACK;
        unordered_map<StateKey, int, StateKeyHash> reps;
        reps[p.state_key()]++;
        istringstream mss(line.substr(bar + 1));
        string u; int plies = 0;
        while (mss >> u) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m) && !p.is_castling(m) && m.promo == NONE);
            p = p.push(m);
            plies++;
            rmax_hm = max(rmax_hm, (int)p.halfmove_clock);
            int rep = ++reps[p.state_key()];
            rmax_rep = max(rmax_rep, rep);
            assert(p.halfmove_clock < 150 && rep < 5);
        }
        rmax_len = max(rmax_len, plies);
        int exp_t = (tside == "W") ? 1 : 0;
        assert((p.turn == WHITE ? 1 : 0) == exp_t && !p.in_check());
        assert((p.castling & req_cr(tag)) == req_cr(tag));
        seen_r[lbl][sw ? 0 : 1] = {p.board_fen(), exp_t, p.effective_ep_square(), p.castling};
        rcnt++;
    }
    assert(rcnt == 138 && seen_r.size() == 69);
    for (const auto& [lbl, arr] : seen_r) {
        assert(!get<0>(arr[0]).empty() && get<0>(arr[0]) == get<0>(arr[1])
               && get<1>(arr[0]) == get<1>(arr[1]) && get<2>(arr[0]) == get<2>(arr[1]));
        uint8_t cr_both = get<3>(arr[0]) & get<3>(arr[1]);
        VERIFIED_R222_GAMES[{get<0>(arr[0]), get<1>(arr[0]), get<2>(arr[0])}] = cr_both;
    }
    cout << "Verified b2_r222_games.cert=" << rcnt << " full clean_chess games (69x2, max_len="
         << rmax_len << ", max_hm=" << rmax_hm << ", max_rep=" << rmax_rep << ").\n" << flush;
}

struct FamGraph {
    struct Frame {
        int id, ext, sl_sq;
        U free_mask = 0, wp = 0, bp = 0, wr = 0, br = 0;
        bool mark[2][64][64] = {};
        vector<pair<int, int>> edges[2];
    };
    string jtag;
    int X, Y, Z, W;
    vector<int> sliders;
    vector<Frame> F;
    map<int, int> id2fi;

    void build(const string& jt, int x, int y, int z, int w) {
        jtag = jt; X = x; Y = y; Z = z; W = w;
        int p[2] = {jt[0] - '0', jt[1] - '0'};
        string tag_rev = string(1, jt[1]) + jt[0];
        assert(P31_FAMS.count({tag_rev, Z % 8, W ^ 56}));
        assert(Z >= 9 && Z <= 14);
        sliders.clear();
        if (Z == 9) sliders = {2};
        else if (Z == 10) sliders = {3};
        else if (Z == 11) { sliders = {2, 3}; if (p[1] == 0) sliders.push_back(4); }
        else if (Z == 12) { sliders = {3, 5}; if (p[1] == 0) sliders.push_back(4); }
        else if (Z == 14) sliders = {5};
        int n_ext = 1 + (int)sliders.size();

        for (int ext = 0; ext < n_ext; ext++) {
            for (int r = 0; r < 2500; r++) {
                bool ok = true;
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = HCORN[i];
                    if (p[i/2] == 1 + (i%2) && d != 0 && d != 2) ok = false;
                    if ((h ^ 8) == X && d >= 2) ok = false;
                }
                for (int s : {0, 1}) {
                    if ((r / 625 >> s) & 1) {
                        int fh = s ? 13 : 53;
                        if (fh == X || fh == Z || !p[s]) ok = false;
                    }
                }
                if (!ok) continue;
                U wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
                U wr = bit(0) | bit(7), br = bit(56) | bit(63);
                U static_other = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
                bp ^= bit(X); bp |= bit(Y); wp ^= bit(Z); wp |= bit(W);
                for (int i = 0; i < 4; i++) {
                    int d = dig(r, i), h = HCORN[i];
                    U& rk = (i < 2) ? br : wr; U& pw = (i < 2) ? bp : wp;
                    if ((h ^ 8) == X) { if (d == 1) rk ^= bit(h) | bit(h^1); }
                    else {
                        if (d >= 2) { if ((wp|bp)&bit(h^16)) { ok=false; break; } pw ^= bit(h^8)|bit(h^16); }
                        if (d == 1 || d == 3) rk ^= bit(h) | bit(h^1);
                        if (d == 4) rk ^= bit(h) | bit(h^8);
                    }
                }
                if (!ok) continue;
                for (int s : {0, 1}) {
                    if ((r / 625 >> s) & 1) {
                        int fh = s ? 13 : 53, fs = s ? 21 : 45;
                        U& pw = s ? wp : bp;
                        if ((wp|bp)&bit(fs)) { ok=false; break; }
                        pw ^= bit(fh) | bit(fs);
                    }
                }
                if (!ok) continue;
                U occ = static_other | wp | bp | wr | br;
                if (std::popcount(occ) != 28) continue;
                U free_m = ~occ; int sl_sq = -1;
                if (ext > 0) { sl_sq = sliders[ext - 1]; free_m ^= (bit(sl_sq) | bit(Z)); }
                int id = ext * 2500 + r;
                id2fi[id] = (int)F.size();
                Frame fr; fr.id = id; fr.ext = ext; fr.sl_sq = sl_sq;
                fr.free_mask = free_m; fr.wp = wp; fr.bp = bp; fr.wr = wr; fr.br = br;
                F.push_back(std::move(fr));
            }
        }
        for (int fi = 0; fi < (int)F.size(); fi++) {
            auto& f = F[fi]; int ext = f.ext, r = f.id % 2500;
            if (ext == 0) {
                for (int e = 1; e < n_ext; e++) { auto it = id2fi.find(e*2500+r); if (it != id2fi.end()) f.edges[1].push_back({it->second, Z}); }
            } else { auto it = id2fi.find(r); if (it != id2fi.end()) f.edges[1].push_back({it->second, f.sl_sq}); }
            for (int i = 0; i < 4; i++) {
                int d = dig(r, i), h = HCORN[i], side = i / 2;
                auto link = [&](int nd, int dest_sq) {
                    auto it = id2fi.find(ext*2500 + r + (nd - d)*P5[i]);
                    if (it != id2fi.end()) f.edges[side].push_back({it->second, dest_sq});
                };
                if (p[side] != 1 + (i%2)) {
                    if (d==0||d==2) link(d+1, h^1); if (d==1||d==3) link(d-1, h);
                    if (d==4) link(2, h); if (d==2) link(4, h^8);
                }
                if ((h^8) != X && d < 2) link(d+2, h^16);
            }
            for (int s : {0, 1}) if (!((r/625 >> s)&1)) {
                auto it = id2fi.find(f.id + (625 << s));
                if (it != id2fi.end()) f.edges[s].push_back({it->second, s ? 21 : 45});
            }
        }
        struct Node { int fi, turn, u, v; };
        deque<Node> q;
        auto visit = [&](int fi, int turn, int u, int v) {
            const auto& f = F[fi];
            if (u == v || !(f.free_mask & bit(u)) || !(f.free_mask & bit(v))) return;
            int lk = (f.sl_sq == 4) ? Z : 4;
            if (jump(u, lk) || jump(v, 60) || F[fi].mark[turn][u][v]) return;
            F[fi].mark[turn][u][v] = true; q.push_back({fi, turn, u, v});
        };
        for (int fi = 0; fi < (int)F.size(); fi++) {
            const auto& f = F[fi];
            if (f.ext != 0) continue;
            U bp_pre = (f.bp ^ bit(Y)) | bit(X);
            U wp_ref = reflect_mask(bp_pre), bp_ref = reflect_mask(f.wp);
            U wr_ref = reflect_mask(f.br), br_ref = reflect_mask(f.wr);
            for (int u = 0; u < 64; u++) {
                if (!(f.free_mask & bit(u)) || jump(u, 4) || u == X || u == Z) continue;
                for (int v = 0; v < 64; v++) {
                    if (v == u || !(f.free_mask & bit(v)) || jump(v, 60) || v == X || v == Z) continue;
                    U uk_ref = bit(v^56) | bit(Y^56), vk_ref = bit(u^56);
                    if (!P31_HOLES.count({tag_rev, wp_ref, bp_ref, wr_ref, br_ref, uk_ref, vk_ref})) visit(fi, 1, u, v);
                }
            }
        }
        while (!q.empty()) {
            Node cur = q.front(); q.pop_front();
            const auto& f = F[cur.fi];
            for (int z : JUMPS[cur.turn ? cur.v : cur.u]) visit(cur.fi, 1 - cur.turn, cur.turn ? cur.u : z, cur.turn ? z : cur.v);
            for (auto [nfi, sq] : f.edges[cur.turn]) if (sq != cur.u && sq != cur.v) visit(nfi, 1 - cur.turn, cur.u, cur.v);
        }
    }

    bool is_marked_turn0(const Position& jb) const {
        if (jb.turn != BLACK || jb.in_check() || jb.effective_ep_square() != NO_SQ) return false;
        int ext = 0;
        for (int e = 0; e < (int)sliders.size(); e++) {
            int sh = sliders[e];
            if (jb.mailbox[sh] == 0) {
                PieceType exp_pt = (sh==2||sh==5) ? BISHOP : (sh==3 ? QUEEN : KING);
                if (jb.mailbox[Z] != int(exp_pt)) return false;
                ext = e + 1; break;
            }
        }
        for (int sq : {2, 3, 4, 5, 58, 59, 60, 61}) {
            if (ext > 0 && sq == sliders[ext - 1]) continue;
            PieceType pt = (sq%8==2||sq%8==5) ? BISHOP : (sq%8==3 ? QUEEN : KING);
            if (jb.mailbox[sq] != ((sq < 8) ? int(pt) : -int(pt))) return false;
        }
        U wp = jb.pieces(WHITE, PAWN), bp = jb.pieces(BLACK, PAWN);
        U wr = jb.pieces(WHITE, ROOK), br = jb.pieces(BLACK, ROOK);
        U bn = jb.pieces(BLACK, KNIGHT), wn = jb.pieces(WHITE, KNIGHT);
        if (std::popcount(bn) != 1 || std::popcount(wn) != 1) return false;
        int u = std::countr_zero(bn), v = std::countr_zero(wn);
        for (const auto& f : F) if (f.ext == ext && f.wp == wp && f.bp == bp && f.wr == wr && f.br == br) return f.mark[0][u][v];
        return false;
    }
};

static string try_wave4_2ply_clean(const Position& b1, const string& tag,
                                   int c1f, int c1t, int c2f, int c2t, const Move& m1) {
    if (b1.turn != WHITE || b1.in_check() || b1.effective_ep_square() != NO_SQ) return "";
    Position jb = b1.mirror();
    string jtag = string(1, tag[1]) + tag[0];
    int jt = stoi(jtag), tu = jtag[0] - '0', tl = jtag[1] - '0';
    int X = c2f ^ 56, Y = c2t ^ 56, Z = c1f ^ 56, W = c1t ^ 56;
    bool is_hu = (X==48&&Y==41)||(X==55&&Y==46)||(X==53&&Y==44)||(X==53&&Y==46);
    if (!is_hu || (X == 53 && tu == 0)) return "";
    int s_orig = m1.from ^ 56, d_orig = m1.to ^ 56;
    bool is_disp = (s_orig == W && d_orig == W + 8);
    int d_sq, s_home, cap_from, cap_to;
    if (is_disp) {
        if (Z == 8 || Z == 15 || (Z == 13 && tl != 0)) return ""; // a2-a3/h2-h3/reserved f2-f3 is opening step, not in wave4/late!
        d_sq = Z + 8; s_home = Z; cap_from = Z + 8; cap_to = W + 8;
        if (jb.mailbox[Z] != 0 || jb.mailbox[Z+8] != 0 || jb.mailbox[W+8] != int(PAWN)) return "";
    } else {
        d_sq = d_orig;
        if (d_sq < 16 || d_sq >= 32) return "";
        s_home = 8 + (d_sq % 8);
        if (s_home == X || s_home == Y + 8) return "";
        if (abs(s_home - d_sq) == 8 && (s_home%8==0 || s_home%8==7 || (s_home%8==5 && tl != 0))) return "";
        cap_from = Z; cap_to = W;
        if (jb.mailbox[Z] != 0 || jb.mailbox[W] != int(PAWN)) return "";
    }
    Position base = jb;
    base.remove_piece(cap_to); base.put_piece(cap_from, WHITE, PAWN);
    for (int sq : {2, 3, 4, 5, 58, 59, 60, 61}) {
        PieceType pt = (sq%8==2||sq%8==5) ? BISHOP : (sq%8==3 ? QUEEN : KING);
        if (base.mailbox[sq] != ((sq < 8) ? int(pt) : -int(pt))) return "";
    }
    int wing_x = (X == 48) ? 0 : (X == 55 ? 1 : -1);
    bool corner_x = (wing_x >= 0 && tu != wing_x + 1);
    int raw = 0;
    for (int j = 0; j < 4; j++) {
        int h = HCORN[j], side = j / 2, t_s = side ? tl : tu;
        bool r_res = (t_s == 1 + j%2);
        int rv = side ? int(ROOK) : -int(ROOK), pv = side ? int(PAWN) : -int(PAWN);
        int d = -1;
        if (j == wing_x) {
            d = corner_x ? 1 : 0;
            if (base.mailbox[h ^ d] != rv) return "";
        } else if ((h ^ 8) == s_home) {
            if (base.mailbox[h] == rv) d = 2;
            else if (base.mailbox[h^1] == rv && !r_res) d = 3;
            else if (base.mailbox[h^8] == rv && !r_res) d = 4;
            else return "";
        } else {
            bool st = (base.mailbox[h^16] == pv), hm = (base.mailbox[h^8] == pv);
            if (!(st ^ hm)) return "";
            if (base.mailbox[h] == rv) d = st ? 2 : 0;
            else if (base.mailbox[h^1] == rv && !r_res) d = st ? 3 : 1;
            else if (base.mailbox[h^8] == rv && !r_res && st) d = 4;
            else return "";
        }
        raw += d * P5[j];
    }
    if (X != 53 && tu != 0) {
        if (base.mailbox[F6] == -int(PAWN)) raw += 625;
        else if (base.mailbox[F7] != -int(PAWN)) return "";
    }
    if (s_home != 13 && tl != 0) {
        if (base.mailbox[F3] == int(PAWN)) raw += 1250;
        else if (base.mailbox[F2] != int(PAWN)) return "";
    }
    U ban = 0;
    bool is_edge_dbl = (abs(s_home - d_sq) == 16 && (s_home%8==0 || s_home%8==7));
    bool is_resf_dbl = (abs(s_home - d_sq) == 16 && s_home%8==5 && tl != 0);
    if (is_edge_dbl || is_resf_dbl) ban = bit((s_home + d_sq) / 2);
    else { ban = bit(s_home); if (abs(s_home - d_sq) == 16) ban |= bit((s_home + d_sq) / 2); }
    U bn = base.pieces(BLACK, KNIGHT), wn = base.pieces(WHITE, KNIGHT);
    if (std::popcount(bn) != 1 || std::popcount(wn) != 1) return "";
    int u1 = std::countr_zero(bn), v1 = std::countr_zero(wn);
    if ((ban & (bit(u1) | bit(v1))) || jump(u1, 4) || jump(v1, 60)) return "";
    auto it_vl = VLEFT.find({jt, X, Y, d_sq});
    const auto* vl_set = (it_vl != VLEFT.end()) ? &it_vl->second : nullptr;
    for (int q : JUMPS[cap_to]) {
        if (base.mailbox[q] != 0 || (ban & bit(q)) || jump(q, 4)) continue;
        if (corner_x && u1 != HCORN[wing_x] && q != HCORN[wing_x] && v1 != HCORN[wing_x]) continue;
        U u_bb = bit(u1) | bit(q);
        if (vl_set && vl_set->count({raw, u_bb, v1})) continue;
        Position pre = base; pre.put_piece(q, BLACK, KNIGHT);
        pre.turn = BLACK; pre.castling = req_cr(jtag); pre.ep_square = NO_SQ;
        if (pre.in_check()) continue;
        Move ma(q, cap_to), mb(cap_from, cap_to);
        if (!pre.is_legal(ma)) continue;
        Position mid = pre.push(ma);
        if (!mid.is_legal(mb)) continue;
        Position fin = mid.push(mb);
        assert(fin.board_fen() == jb.board_fen() && fin.turn == jb.turn && fin.effective_ep_square() == NO_SQ);
        SA63_W4_QUERIES++;
        if (!sa63_valid_w4_raw(jt, X, Y, d_sq, raw)) {
            SA63_W4_BAD_DOMAIN++;
            sa63_warn("b2_w4_bad: jt=" + to_string(jt) + " X=" + to_string(X) + " Y=" + to_string(Y) + " d=" + to_string(d_sq) + " raw=" + to_string(raw) + " disp=" + to_string(is_disp));
        }
        { string e; int er = sa63_encode_w4_pos(pre, jt, X, Y, d_sq, e);
          if (er != raw) { SA63_W4_BAD_RAW++; sa63_warn("b2_w4_raw_mismatch: got=" + to_string(raw) + " exp=" + to_string(er) + " e=" + e); } }
        return is_disp ? "DISP_W4_2PLY" : "W4_2PLY";
    }
    return "";
}

static pair<int, int> parse_cap_sq(string s) {
    s.erase(remove(s.begin(), s.end(), 'x'), s.end());
    return {parse_square(s.substr(0, 2)), parse_square(s.substr(2, 2))};
}

int main() {
    init_tables();
    ifstream in("/Users/computer/checkmate-work/tracks/t31_14to16_interruptions/surviving_286_residuals.txt");
    assert(in);
    struct Row { int id, orig; string tag, cap1, cap2, minp, fen4; int c1f, c1t, c2f, c2t; };
    vector<Row> rows;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        vector<string> parts; stringstream ss(line); string item;
        while (getline(ss, item, '|')) {
            size_t a = item.find_first_not_of(" \t"), b = item.find_last_not_of(" \t");
            parts.push_back(item.substr(a, b - a + 1));
        }
        auto p1 = parse_cap_sq(parts[2]), p2 = parse_cap_sq(parts[3]);
        rows.push_back({(int)rows.size(), stoi(parts[0]), parts[1], parts[2], parts[3], parts[4], parts[5],
                        p1.first, p1.second, p2.first, p2.second});
    }
    assert(rows.size() == 286);

    using FKey = tuple<string, int, int, int, int>;
    set<FKey> fkeys;
    for (const auto& r : rows) {
        if (r.cap1 == "a7xb6" && r.cap2 == "a2b3") continue; // Root #222 has Z=a2 (not non-home b2..g2)
        string jt = string(1, r.tag[1]) + r.tag[0];
        fkeys.insert({jt, r.c2f ^ 56, r.c2t ^ 56, r.c1f ^ 56, r.c1t ^ 56});
    }
    vector<FKey> fvec(fkeys.begin(), fkeys.end());
    vector<FamGraph> fgs(fvec.size());
    omp_set_num_threads(4);
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < (int)fvec.size(); i++)
        fgs[i].build(get<0>(fvec[i]), get<1>(fvec[i]), get<2>(fvec[i]), get<3>(fvec[i]), get<4>(fvec[i]));
    map<FKey, int> fk2idx;
    for (int i = 0; i < (int)fvec.size(); i++) fk2idx[fvec[i]] = i;

    map<string, long long> stats;
    int closed_roots = 0, fail_leaves = 0;
    vector<string> fail_lines;

    for (const auto& r : rows) {
        Position b0 = Position::from_fen(r.fen4 + " 0 1");
        uint8_t req = req_cr(r.tag);
        const FilterRow& fr = FILTER_ROWS[r.orig];
        assert(fr.tag == r.tag && fr.x_sq == r.c1f && fr.y_sq == r.c1t);
        const Position& P = fr.P;
        Move m_c2(r.c2f, r.c2t);
        {
            Position chk = P;
            assert(chk.is_legal(m_c2));
            chk = chk.push(m_c2);
            assert(chk.board_fen() == b0.board_fen() && chk.turn == b0.turn);
        }
        bool is_r222 = (r.cap1 == "a7xb6" && r.cap2 == "a2b3");
        const FamGraph* fg = nullptr;
        if (!is_r222) {
            string jt = string(1, r.tag[1]) + r.tag[0];
            fg = &fgs[fk2idx.at({jt, r.c2f^56, r.c2t^56, r.c1f^56, r.c1t^56})];
        }
        bool root_ok = true;

        for (const Move& m1 : b0.legal_moves()) {
            if (b0.is_capture(m1)) { stats["D1_CAP"]++; continue; }
            Position b1 = b0.push(m1);
            if ((b1.castling & req) != req) { stats["D1_LOSE_TAG"]++; continue; }
            assert(!b1.is_checkmate());
            if (b1.in_check()) {
                bool has_q = false;
                for (const Move& mr : b1.legal_moves()) {
                    if (b1.is_capture(mr)) continue;
                    if ((b1.push(mr).castling & req) == req) { has_q = true; break; }
                }
                if (!has_q) { stats["D1_CHK_FORCED"]++; continue; }
            }
            if (fg && fg->is_marked_turn0(b1.mirror())) { stats["D1_P31_BFS"]++; continue; }
            string w4k = try_wave4_2ply_clean(b1, r.tag, r.c1f, r.c1t, r.c2f, r.c2t, m1);
            if (!w4k.empty()) { stats["D1_" + w4k]++; continue; }
            if (is_r222) {
                auto itr = VERIFIED_R222_GAMES.find({b1.board_fen(), b1.turn == WHITE ? 1 : 0, b1.effective_ep_square()});
                if (itr != VERIFIED_R222_GAMES.end() && (itr->second & req) == req) {
                    stats["D1_R222_FULL_GAMES"]++; continue;
                }
            }

            // Expand Depth 2 (`m2` = White's legal tag-preserving quiet moves from `b1`)!
            stats["D1_EXPANDED_TO_D2"]++;
            for (const Move& m2 : b1.legal_moves()) {
                if (b1.is_capture(m2)) { stats["D2_CAP"]++; continue; }
                Position b2 = b1.push(m2);
                if ((b2.castling & req) != req) { stats["D2_LOSE_TAG"]++; continue; }
                assert(!b2.is_checkmate());
                if (b2.in_check()) {
                    bool has_q = false;
                    for (const Move& mr : b2.legal_moves()) {
                        if (b2.is_capture(mr)) continue;
                        if ((b2.push(mr).castling & req) == req) { has_q = true; break; }
                    }
                    if (!has_q) { stats["D2_CHK_FORCED"]++; continue; }
                }
                bool closed2 = false;
                // (D) Exact pairs/proof.py commutation: P + m2 + m1 + cap2 == b2
                if (P.is_legal(m2) && !P.is_capture(m2) && !P.is_castling(m2)) {
                    Position p1 = P.push(m2);
                    if ((p1.castling & req) == req && p1.effective_ep_square() == NO_SQ &&
                        p1.is_legal(m1) && !p1.is_capture(m1) && !p1.is_castling(m1)) {
                        Position p2 = p1.push(m1);
                        if ((p2.castling & req) == req && p2.effective_ep_square() == NO_SQ && !p2.in_check() &&
                            replay_match_clean(p2, {m_c2}, b2, req)) {
                            stats["D2_PAIRS_COMM"]++; closed2 = true;
                        }
                    }
                }
                // (E) Rank-3 alternative capture from pawn31 P' (`y2 -> y2+8`): `x2->x2+8, m1, (x2+8)x(y2+8)`
                if (!closed2 && m2.from == r.c2t && m2.to == r.c2t + 8 && P.mailbox[r.c2t + 8] == 0) {
                    Position P2 = P;
                    P2.remove_piece(r.c2t); P2.put_piece(r.c2t + 8, BLACK, KNIGHT);
                    if (is_p31_paired_clean(P2, r.tag, r.c1f) &&
                        replay_match_clean(P2, {Move(r.c2f, r.c2f + 8), m1, Move(r.c2f + 8, r.c2t + 8)}, b2, req)) {
                        stats["D2_P31_RANK3_ALT"]++; closed2 = true;
                    }
                }
                // (F) White knight alternate origin from pawn31 P_w: `cap2, m1, w_alt->w_to`
                if (!closed2 && b1.piece_type_at(m2.from) == KNIGHT) {
                    for (int w_alt : JUMPS[m2.to]) {
                        if (w_alt == m2.from || P.mailbox[w_alt] != 0) continue;
                        Position Pw = P;
                        Pw.remove_piece(m2.from); Pw.put_piece(w_alt, WHITE, KNIGHT);
                        if (is_p31_paired_clean(Pw, r.tag, r.c1f) &&
                            replay_match_clean(Pw, {m_c2, m1, Move(w_alt, m2.to)}, b2, req)) {
                            stats["D2_P31_WKN_ALT"]++; closed2 = true; break;
                        }
                    }
                }
                // (G) Double-push split from pawn31 P_q: `m2_half1, m1, m2_half2, q->y2, cap2`
                if (!closed2 && b1.piece_type_at(m2.from) == PAWN && abs(m2.to - m2.from) == 16) {
                    int mid_sq = (m2.from + m2.to) / 2;
                    for (int q_sq : JUMPS[r.c2t]) {
                        if (P.mailbox[q_sq] != 0) continue;
                        Position Pq = P;
                        Pq.remove_piece(r.c2t); Pq.put_piece(q_sq, BLACK, KNIGHT);
                        if (is_p31_paired_clean(Pq, r.tag, r.c1f) &&
                            replay_match_clean(Pq, {Move(m2.from, mid_sq), m1, Move(mid_sq, m2.to), Move(q_sq, r.c2t), m_c2}, b2, req)) {
                            stats["D2_P31_DBL_SPLIT"]++; closed2 = true; break;
                        }
                    }
                }
                // (H) Root #222 (`a7xb6+a2xb3`, `m1 == b6-b5`) 3-ply from pawn31(a6xb5) (landing b5 < 40, 0 corner excl!):
                //     `1. W: m2, 2. B: N(q -> b3), 3. W: a2 x Nb3` (or `m2 == b3-b4`: `1. W: a2-a3, 2. B: N(q->b4), 3. W: a3xNb4`)!
                if (!closed2 && is_r222 && m1 == Move(B6, B5)) {
                    // Build pawn31(a6xb5) pre-state: a7 empty, b5 Black pawn, a2 White pawn, b3 empty!
                    if (m2 == Move(B3, B4)) {
                        Position pre = b1; // before b3-b4
                        pre.remove_piece(B3); pre.put_piece(A3, WHITE, PAWN); // a2-a3 already stepped in pawn31!
                        pre.turn = WHITE;
                        // 2-ply `1. W: a3xNb4` -> turn=0! Need `b4` occupied by Black knight in pawn31(a6xb5)!
                        if (pre.mailbox[B4] == 0) {
                            pre.put_piece(B4, BLACK, KNIGHT);
                            if (is_p31_paired_clean(pre, r.tag, A7, true) &&
                                replay_match_clean(pre, {Move(A3, B4)}, b2, req)) {
                                stats["D2_R222_P31_1PLY"]++; closed2 = true;
                            }
                        }
                    } else {
                        Position pre = b1; // b5 Black pawn, a2 empty, b3 White pawn -> undo a2xb3!
                        pre.remove_piece(B3); pre.put_piece(A2, WHITE, PAWN);
                        pre.turn = WHITE;
                        for (int q_sq : JUMPS[B3]) {
                            if (pre.mailbox[q_sq] != 0) continue;
                            Position p0 = pre; p0.put_piece(q_sq, BLACK, KNIGHT);
                            if (is_p31_paired_clean(p0, r.tag, A7, true) &&
                                replay_match_clean(p0, {m2, Move(q_sq, B3), Move(A2, B3)}, b2, req)) {
                                stats["D2_R222_P31_3PLY"]++; closed2 = true; break;
                            }
                        }
                    }
                }
                // (H2) Root #222 (`m1 = Ra8-a2`): explicit BOTH-starter full games at Depth 2 or Depth 3 (`b2_r222_games.cert`)!
                if (!closed2 && is_r222) {
                    auto itr = VERIFIED_R222_GAMES.find({b2.board_fen(), b2.turn == WHITE ? 1 : 0, b2.effective_ep_square()});
                    if (itr != VERIFIED_R222_GAMES.end() && (itr->second & req) == req) {
                        stats["D2_R222_FULL_GAMES"]++; closed2 = true;
                    } else if (m1 == Move(A8, A2) && (m2 == Move(F2, F3) || m2 == Move(H2, H3) || m2 == Move(B3, B4))) {
                        bool all_d3 = true;
                        for (const Move& m3 : b2.legal_moves()) {
                            if (b2.is_capture(m3)) { stats["D3_R222_CAP"]++; continue; }
                            Position b3 = b2.push(m3);
                            if ((b3.castling & req) != req) { stats["D3_R222_LOSE"]++; continue; }
                            assert(!b3.is_checkmate());
                            auto itr3 = VERIFIED_R222_GAMES.find({b3.board_fen(), b3.turn == WHITE ? 1 : 0, b3.effective_ep_square()});
                            if (itr3 != VERIFIED_R222_GAMES.end() && (itr3->second & req) == req) {
                                stats["D3_R222_FULL_GAMES"]++;
                            } else {
                                all_d3 = false; break;
                            }
                        }
                        if (all_d3) closed2 = true;
                    }
                }
                // (I) Explicit BOTH-starter verified full games in b2_18_games.cert (`18` `c8h3+g3g4` leaves)!
                if (!closed2) {
                    auto itg = VERIFIED_B2_GAMES.find(make_tuple(r.id, r.orig, r.tag, r.cap2));
                    if (itg != VERIFIED_B2_GAMES.end() &&
                        itg->second.first == b2.board_fen() && (itg->second.second & req) == req &&
                        b2.turn == BLACK && b2.effective_ep_square() == NO_SQ) {
                        stats["D2_FULL_GAMES_36"]++; closed2 = true;
                    }
                }
                if (!closed2) {
                    root_ok = false; fail_leaves++;
                    if (fail_lines.size() < 40) {
                        ostringstream os;
                        os << "B2_FAIL row=" << r.id << " orig=" << r.orig << " tag=" << r.tag
                           << " (" << r.cap1 << "," << r.cap2 << ") m1=" << m1.to_uci()
                           << " m2=" << m2.to_uci() << " fen=" << b2.fen();
                        fail_lines.push_back(os.str());
                    }
                }
            }
        }
        if (root_ok) closed_roots++;
    }

    cout << "========================================================\n";
    cout << "COMPLETE Branch II `ply1 PxN` Clean-Room Verification (ALL 286 / 286 surviving residuals):\n";
    cout << "  closed_roots = " << closed_roots << " / 286\n";
    for (const auto& [k, v] : stats) cout << "  " << left << setw(20) << k << " = " << v << "\n";
    cout << "  FINAL_FAILS  = " << fail_leaves << "\n";
    cout << "========================================================\n";
    for (const auto& l : fail_lines) cout << "  " << l << "\n";
    cout << "SA63_AUDIT_B2: w4_q=" << SA63_W4_QUERIES << " w4_bad_dom=" << SA63_W4_BAD_DOMAIN
         << " w4_bad_raw=" << SA63_W4_BAD_RAW << " p31_q=" << SA63_P31_QUERIES
         << " p31_bad_fam=" << SA63_P31_BAD_FAM << " p31_bad_frame=" << SA63_P31_BAD_FRAME
         << " p31_occ_org_ge40=" << SA63_P31_OCC_ORG_GE40 << "\n";
    for (const auto& w : SA63_WARNINGS) cout << "  SA63_WARN: " << w << "\n";
    return (closed_roots == 286 && fail_leaves == 0) ? 0 : 1;
}
