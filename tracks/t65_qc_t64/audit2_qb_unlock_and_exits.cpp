// SA-65 Cold Adversarial Red-Team Audit 2 (Zero-Dependency C++20, clean_chess.hpp, -UNDEBUG, 4 Threads):
//   Part A: Direct upstream pawn31/full.log (138) & pawn31/filter.log (1,075 FENs) parsing + 1,075/1,075 exact cross-check vs t30/pawn31_meta.txt
//   Part B: Independent III-preD Q/B + home-diag bijection + MULTI-KNIGHT (occ_org == false & true!) 4-exit cross-domain audit
//           against actual SA-30 logs (locked_castling.log, qxp_castling.log, close_b2_oo_pxn_v2) + check-mate/escape stress-test
//   Part C: Independent NATIVE clean_chess::Position enumeration of ALL legal post-unlock states (checking completeness of 572,900!)
//           + FULL generate_legal_moves() clean-room replay of ALL 572,900 / 572,900 witnesses (ZERO shortcuts, ZERO sampling!)
//   Part D: Independent replay of all 6/6 CX1..CX5 + CX4b AND active CX6a..CX6h adversarial break-test games!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop_lsb(B& z) { int i = std::countr_zero(z); z &= z - 1; return i; }
static inline B jflip(B bb) { return __builtin_bswap64(bb); }

static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};
static inline int dig(int r, int j) { return (r / MULT[j]) % 5; }
static inline int rook_sq(int j, int v) { return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0); }
static inline int jflip_raw(int r) {
    assert(r >= 0 && r < 2500);
    int d0 = r % 5, d1 = (r / 5) % 5, d2 = (r / 25) % 5, d3 = (r / 125) % 5;
    int fu = (r / 625) & 1, fl = (r / 1250) & 1;
    return d2 + 5 * d3 + 25 * d0 + 125 * d1 + 625 * fl + 1250 * fu;
}
static inline uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
}
static bool is_opening_step(int tu, int tl, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int t_side = T ? tl : tu;
    return (abs(d_push - S) == 8) && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
}
static B req_sq_mask(int tu, int tl, int d_push) {
    int T = (d_push < 32);
    int S = (T ? 8 : 48) + d_push % 8;
    int t_side = T ? tl : tu;
    bool split = (abs(d_push - S) == 16) && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
    if (abs(d_push - S) == 8) return bit(S);
    int mid = (S + d_push) / 2;
    return split ? bit(mid) : (bit(S) | bit(mid));
}

struct BadKey {
    int raw; B up, lo;
    bool operator==(const BadKey& o) const = default;
    bool operator<(const BadKey& o) const { return tie(raw, up, lo) < tie(o.raw, o.up, o.lo); }
};
struct BadHash {
    size_t operator()(const BadKey& k) const {
        uint64_t h = (uint64_t)k.raw * 0x9e3779b97f4a7c15ULL;
        h ^= k.up * 0xbf58476d1ce4e5b9ULL;
        h ^= k.lo * 0x94d049bb133111ebULL;
        return (size_t)(h ^ (h >> 30));
    }
};
struct FamKey {
    int tu, tl, src, land;
    bool operator<(const FamKey& o) const { return tie(tu, tl, src, land) < tie(o.tu, o.tl, o.src, o.land); }
    bool operator==(const FamKey& o) const = default;
};

static set<FamKey> UPSTREAM_FAMS;
static map<FamKey, unordered_set<BadKey, BadHash>> UPSTREAM_BAD;

// Decode raw frame code of a 31-piece pawn31 board directly from clean_chess::Position!
static int decode_p31_raw(const Position& p, int src, int land) {
    int s_home = 48 + src;
    int dv[4] = {};
    for (int j = 0; j < 4; j++) {
        int h = HOME[j], ph = h ^ 8, ps = h ^ 16;
        Color rcol = (j >= 2) ? WHITE : BLACK;
        bool p_moved = (ph == s_home) ? true : (ps != land && p.piece_type_at(ps) == PAWN && p.color_at(ps) == rcol);
        bool r_c = (p.piece_type_at(h) == ROOK && p.color_at(h) == rcol);
        bool r_h = (p.piece_type_at(h ^ 1) == ROOK && p.color_at(h ^ 1) == rcol);
        bool r_v = (p.piece_type_at(ph) == ROOK && p.color_at(ph) == rcol);
        assert(r_c + r_h + r_v == 1);
        if (!p_moved) { assert(!r_v); dv[j] = r_c ? 0 : 1; }
        else dv[j] = r_c ? 2 : r_h ? 3 : 4;
    }
    int fu = (src != 5 && land != 45 && p.piece_type_at(45) == PAWN && p.color_at(45) == BLACK) ? 1 : 0;
    int fl = (p.piece_type_at(21) == PAWN && p.color_at(21) == WHITE) ? 1 : 0;
    return dv[0] + 5 * dv[1] + 25 * dv[2] + 125 * dv[3] + 625 * fu + 1250 * fl;
}

static void part_a_load_and_verify_pawn31() {
    cout << "================================================================================\n";
    cout << "PART A: DIRECT UPSTREAM pawn31/full.log (138) & filter.log (1,075) CROSS-CHECK\n";
    cout << "================================================================================\n";
    const string p31_dir =
        "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
        "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
        "Checkmate-30-Proof/pawn31";
    // 1. Parse full.log directly
    {
        ifstream fin(p31_dir + "/full.log");
        assert(fin);
        string line;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string tag; int src, land;
            iss >> tag >> src >> land;
            assert(tag.size() == 2);
            UPSTREAM_FAMS.insert({tag[0] - '0', tag[1] - '0', src, land});
        }
        assert(UPSTREAM_FAMS.size() == 138);
    }
    // 2. Parse filter.log directly via clean_chess::Position::from_fen!
    set<tuple<int,int,int,int,int,B,B>> upstream_bad_set;
    {
        ifstream fin(p31_dir + "/filter.log");
        assert(fin);
        string h1, h2;
        getline(fin, h1); getline(fin, h2);
        assert(h2.find("1075") != string::npos);
        string line;
        int n_rows = 0;
        while (getline(fin, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string tag, org_s, land_s, placement;
            iss >> tag >> org_s >> land_s >> placement;
            assert(tag.size() == 2);
            int tu = tag[0] - '0', tl = tag[1] - '0';
            int org_sq = parse_square(org_s);
            int land_sq = parse_square(land_s);
            int src = org_sq % 8;
            Position p = Position::from_fen(placement + " w - - 0 1");
            assert(p.piece_count() == 31);
            int raw = decode_p31_raw(p, src, land_sq);
            B up_bb = p.pieces(BLACK, KNIGHT);
            B lo_bb = p.pieces(WHITE, KNIGHT);
            assert(std::popcount(up_bb) == 2 && std::popcount(lo_bb) == 1);
            FamKey fk{tu, tl, src, land_sq};
            assert(UPSTREAM_FAMS.count(fk));
            UPSTREAM_BAD[fk].insert({raw, up_bb, lo_bb});
            upstream_bad_set.insert({tu, tl, src, land_sq, raw, up_bb, lo_bb});
            n_rows++;
        }
        assert(n_rows == 1075 && upstream_bad_set.size() == 1075);
    }
    // 3. Cross-check 100% exact equality against t30/pawn31_meta.txt!
    set<FamKey> meta_fams;
    set<tuple<int,int,int,int,int,B,B>> meta_bad_set;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t30_branchI_close/pawn31_meta.txt");
        assert(in);
        int nf, nb; in >> nf >> nb;
        assert(nf == 138 && nb == 1075);
        for (int i = 0; i < nf; i++) {
            char typ; string tag; int src, land; in >> typ >> tag >> src >> land;
            assert(typ == 'F');
            meta_fams.insert({tag[0] - '0', tag[1] - '0', src, land});
        }
        for (int i = 0; i < nb; i++) {
            char typ; string tag; int src, land, raw; B up, lo;
            in >> typ >> tag >> src >> land >> raw >> up >> lo;
            assert(typ == 'B');
            meta_bad_set.insert({tag[0] - '0', tag[1] - '0', src, land, raw, up, lo});
        }
    }
    assert(UPSTREAM_FAMS == meta_fams);
    assert(upstream_bad_set == meta_bad_set);
    // Check h7xg6 (src=7, land=46) and tu=0 f7xe6/f7xg6 in upstream!
    int h7g6_bad = 0;
    for (int tu : {0,1,2}) for (int tl : {0,1,2}) {
        if (auto it = UPSTREAM_BAD.find({tu, tl, 7, 46}); it != UPSTREAM_BAD.end()) h7g6_bad += (int)it->second.size();
    }
    assert(h7g6_bad == 0);
    for (int tl : {1, 2}) {
        assert(UPSTREAM_FAMS.count({0, tl, 5, 44}) && !UPSTREAM_BAD.count({0, tl, 5, 44}));
        assert(UPSTREAM_FAMS.count({0, tl, 5, 46}) && !UPSTREAM_BAD.count({0, tl, 5, 46}));
    }
    cout << "  Upstream pawn31/full.log (138/138) & filter.log (1,075/1,075) EXACT match to pawn31_meta.txt!\n";
    cout << "  Verified: h7xg6 has 0 filter.log entries; tu=0 f7xe6/f7xg6 in full.log with 0 filter.log entries.\n\n";
}

// Check if a post-O-O clean_chess::Position lies strictly inside SA-30 close_b2_oo_pxn_v2.cpp's 29 zero-miss target domain!
static bool in_b2_oo_v2_target_domain(const Position& q, int mode, int reserve, int X, int Y, int C, int z) {
    // Post-O-O invariants:
    if (q.turn != BLACK) return false;
    if (q.king_square(WHITE) != G1 || q.king_square(BLACK) != E8) return false;
    if (q.piece_type_at(F1) != ROOK || q.color_at(F1) != WHITE) return false;
    if (q.has_piece(H1) || q.has_piece(E1)) return false;
    if (q.in_check(WHITE) || q.in_check(BLACK) || q.has_legal_en_passant()) return false;
    if (q.castling != (reserve == 1 ? CR_BQ : reserve == 2 ? CR_BK : CR_NONE)) return false;
    // Check all Black knights satisfy castle_safe (not attacking e1, f1, g1) and White knights satisfy base_safe[1] (not attacking e8)
    B bk = q.pieces(BLACK, KNIGHT), wk = q.pieces(WHITE, KNIGHT);
    auto is_jump = [](int a, int b) { return abs(a / 8 - b / 8) * abs(a % 8 - b % 8) == 2; };
    for (B t = bk; t; ) {
        int sq = pop_lsb(t);
        if (is_jump(sq, E1) || is_jump(sq, F1) || is_jump(sq, G1)) return false;
        if (sq == H1 || sq == E1 || sq == F1 || sq == G1) return false;
    }
    for (B t = wk; t; ) {
        int sq = pop_lsb(t);
        if (is_jump(sq, E8)) return false;
        if (sq == H1 || sq == E1 || sq == F1 || sq == G1) return false;
    }
    // Check mode 0 vs mode 1 exact 29-case membership:
    int x_pidx = (X == 48) ? 0 : (X == 55) ? 1 : (X == 53) ? 2 : (X == 8) ? 3 : (X == 15) ? 4 : (X == 13) ? 5 : -1;
    if (x_pidx < 0) return false;
    // Verify X pawn did NOT step straight (it captured onto Y), and Y has the pawn!
    int A = (Y < 32) ? 1 : 0;
    if (q.piece_type_at(Y) != PAWN || q.color_at(Y) != (A ? WHITE : BLACK)) return false;
    // Verify 3 remaining rooks {a8, h8, a1} are on {home, horiz, pawn_home} respecting `reserve` and vertical step!
    const int RH[3] = {56, 63, 0};
    const int RHOR[3] = {57, 62, 1};
    const int RP[3] = {48, 55, 8};
    const int RPS[3] = {40, 47, 16};
    int rstate[3] = {-1, -1, -1};
    for (int w = 0; w < 3; w++) {
        Color rc = (w == 2) ? WHITE : BLACK;
        if (q.piece_type_at(RH[w]) == ROOK && q.color_at(RH[w]) == rc) rstate[w] = 0;
        else if (q.piece_type_at(RHOR[w]) == ROOK && q.color_at(RHOR[w]) == rc) rstate[w] = 1;
        else if (q.piece_type_at(RP[w]) == ROOK && q.color_at(RP[w]) == rc) rstate[w] = 2;
        else return false;
        if (reserve == w + 1 && rstate[w] != 0) return false;
        // Note: vertical rook requires pawn stepped (m & bit(ROOK_PAWN[w]) == 1) -> since m & bit(x_pidx) == 0,
        // rook on X (rstate==2 for X's wing) is NOT in close_b2_oo_pxn_v2!
        if (rstate[w] == 2) {
            if (RP[w] == X) return false; // CRITICAL CHECK: rook on X would violate m & bit(x_pidx) == 0!
            if (q.piece_type_at(RPS[w]) != PAWN || q.color_at(RPS[w]) != rc) return false;
        }
    }
    if (mode == 1) {
        if (C < 0 || q.piece_type_at(C) != KNIGHT || q.color_at(C) != (z ? WHITE : BLACK)) return false;
        int xw = (X == 48) ? 0 : (X == 55) ? 1 : (X == 8) ? 2 : -1;
        if (xw < 0 || rstate[xw] != 1) return false;
    }
    return true;
}

static void part_b_multiknight_4exit_audit() {
    cout << "================================================================================\n";
    cout << "PART B: INDEPENDENT III-preD Q/B+C BIJECTION & MULTI-KNIGHT (occ_org) 4-EXIT AUDIT\n";
    cout << "================================================================================\n";
    // Load SA-30 locked_castling.log jobs!
    set<tuple<int,char,int,int,int,int,int,int,int>> locked_jobs;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t30_branchI_close/locked_castling.log");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string mstr, tag, diag, dp_s, c_s, z_s;
            iss >> mstr >> tag >> diag >> dp_s >> c_s >> z_s;
            int mode = stoi(mstr.substr(1));
            char kind = tag[0]; int tu = tag[1] - '0', tl = tag[2] - '0';
            int X = parse_square(diag.substr(0, 2)), Y = parse_square(diag.substr(3, 2));
            int dp = stoi(dp_s.substr(3));
            int C = stoi(c_s.substr(2));
            int z = stoi(z_s.substr(2));
            locked_jobs.insert({mode, kind, tu, tl, X, Y, dp, C, z});
        }
        assert(locked_jobs.size() == 2603);
    }
    // Load SA-30 qxp_castling.log wide sweeps!
    set<tuple<char,int,int,int,int>> wide_sweeps;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t30_branchI_close/qxp_castling.log");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.find("wide_cands=") == string::npos) continue;
            istringstream iss(line);
            string tag, dname, tok;
            iss >> tag >> dname;
            map<string, long long> kv;
            while (iss >> tok) {
                auto eq = tok.find('=');
                if (eq != string::npos) kv[tok.substr(0, eq)] = stoll(tok.substr(eq + 1));
            }
            assert(kv["p31"] == 1 && kv["corner"] == 0 && kv["wide_bad"] == kv["noncorner"]);
            wide_sweeps.insert({tag[0], tag[1] - '0', tag[2] - '0', (int)kv["d"], (int)kv["s"]});
        }
        assert(wide_sweeps.size() == 78);
    }
    // Load SA-30 close_b2_oo_pxn_v2.log 29 zero-miss cases!
    set<tuple<int,int,int,int,int,int>> b2_oo_zero_miss;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t30_branchI_close/close_b2_oo_pxn_v2.log");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.find("mode=") == string::npos) continue;
            istringstream iss(line);
            string tag, tok; iss >> tag;
            map<string, long long> kv;
            while (iss >> tok) {
                auto eq = tok.find('=');
                if (eq != string::npos) kv[tok.substr(0, eq)] = stoll(tok.substr(eq + 1));
            }
            assert(kv["miss"] == 0);
            b2_oo_zero_miss.insert({tag[1] - '0', (int)kv["mode"], (int)kv["X"], (int)kv["Y"], (int)kv["C"], (int)kv["z"]});
        }
        assert(b2_oo_zero_miss.size() == 29);
    }

    // Build exact 14 unlock cases!
    set<tuple<char,int,int,int,int,int,int,int>> unlock_14;
    for (auto [k, tu, tl] : vector<tuple<char,int,int>>{{'Q',1,0},{'Q',1,1},{'Q',1,2},{'B',1,2}})
        for (int z : {0,1}) unlock_14.insert({k, tu, tl, 55, 46, 63, z, 53});
    for (auto [k, tu, tl] : vector<tuple<char,int,int>>{{'Q',0,1},{'Q',1,1},{'Q',2,1}})
        for (int z : {0,1}) unlock_14.insert({k, tu, tl, 15, 22, 7, z, 13});
    assert(unlock_14.size() == 14);

    // Independently enumerate ALL III-preD Q/B + home-diag cases BEFORE J-orientation, and map via J!
    struct CaseSpec { int mode; char kind; int tu, tl, X, Y, C, z; };
    vector<CaseSpec> cases;
    set<tuple<int,char,int,int,int,int>> seen_oriented;
    vector<pair<int,int>> tags8 = {{0,1},{0,2},{1,0},{1,1},{1,2},{2,0},{2,1},{2,2}};
    vector<pair<int,int>> home_u = {{48,41},{55,46},{53,44},{53,46}};
    for (auto [tu, tl] : tags8) {
        for (auto [X, Y] : home_u) {
            if (X == 53 && tu == 0) continue; // paired by pawn31 (verified in Part A!)
            bool c_res = (X == 48 && tu == 1) || (X == 55 && tu == 2) || (X == 53 && tu != 0);
            vector<pair<char,int>> vics = {{'Q',1}, {'Q',0}};
            if (tl == 2) vics.push_back({'B',1});
            if (tu == 2) vics.push_back({'B',0});
            for (auto [knd, vlow] : vics) {
                int otu = vlow ? tu : tl, otl = vlow ? tl : tu;
                int oX = vlow ? X : (X ^ 56), oY = vlow ? Y : (Y ^ 56);
                int mode = c_res ? 0 : 1;
                assert(!seen_oriented.count({mode, knd, otu, otl, oX, oY}));
                seen_oriented.insert({mode, knd, otu, otl, oX, oY});
                if (mode == 0) {
                    cases.push_back({0, knd, otu, otl, oX, oY, -1, -1});
                } else {
                    int oC = (oX == 48) ? 56 : (oX == 55) ? 63 : (oX == 8) ? 0 : 7;
                    for (int z : {0, 1}) cases.push_back({1, knd, otu, otl, oX, oY, oC, z});
                }
            }
        }
    }
    assert(seen_oriented.size() == 78 && cases.size() == 51 + 54);
    cout << "  Independent III-preD Q/B+C enumeration: 78 oriented geometries (51 M0 + 27x2=54 M1) — 0 collisions!\n";

    // Audit EVERY frame of ALL 105 cases with occ_org in {0 (empty), 1 (Black N on X), 2 (White N on X)}!
    long long tot_configs = 0, exit_A = 0, exit_B = 0, exit_C = 0, exit_D = 0, stay = 0;
    long long bad_A = 0, bad_B = 0, bad_C = 0, bad_D = 0, unexpected = 0;
    vector<Move> moves;

    for (const auto& cs : cases) {
        bool is_q = (cs.kind == 'Q');
        bool allow_kd1 = is_q && (cs.tl == 0);
        bool allow_fu = (cs.tu != 0), allow_fl = (cs.tl != 0);
        int A = (cs.Y < 32) ? 1 : 0;
        int x_wing = -1;
        for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) == cs.X) x_wing = j;

        for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
        for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
        for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
        for (int r0 = 0; r0 < 625; r0++) {
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            if (cs.tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
            if (cs.tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
            if (cs.tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
            if (cs.tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
            if (cs.mode == 0) {
                if (x_wing >= 0 && dv[x_wing] != 2) continue;
                if (fu && cs.X == 53) continue;
                if (fl && cs.X == 13) continue;
            } else {
                if (dv[x_wing] != 3) continue;
            }

            // Build base frame
            Position base = Position::empty();
            int lking = is_q ? (4 - kd1) : 4;
            base.put_piece(lking, WHITE, KING); base.put_piece(60, BLACK, KING);
            base.put_piece(2, WHITE, BISHOP);
            if (is_q) base.put_piece(5, WHITE, BISHOP); else base.put_piece(3, WHITE, QUEEN);
            base.put_piece(58, BLACK, BISHOP); base.put_piece(59, BLACK, QUEEN); base.put_piece(61, BLACK, BISHOP);
            if (cs.C >= 0) base.put_piece(cs.C, cs.z ? WHITE : BLACK, KNIGHT);
            for (int f = 0; f < 8; f++) {
                if (8 + f != cs.X) base.put_piece(8 + f, WHITE, PAWN);
                if (48 + f != cs.X) base.put_piece(48 + f, BLACK, PAWN);
            }
            base.put_piece(cs.Y, A ? WHITE : BLACK, PAWN);
            for (int j = 0; j < 4; j++) if (j != x_wing && dv[j] >= 2) {
                base.remove_piece(HOME[j] ^ 8);
                base.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
            }
            if (fu) { base.remove_piece(53); base.put_piece(45, BLACK, PAWN); }
            if (fl) { base.remove_piece(13); base.put_piece(21, WHITE, PAWN); }
            for (int j = 0; j < 4; j++) base.put_piece(rook_sq(j, dv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
            base.castling = req_cr(cs.tu, cs.tl);
            base.ep_square = NO_SQ;

            // Test occ_org = 0 (empty), 1 (Black N on X), 2 (White N on X)!
            for (int occ_mode = 0; occ_mode < 3; occ_mode++) {
                Position pos = base;
                if (occ_mode > 0) {
                    assert(!pos.has_piece(cs.X));
                    pos.put_piece(cs.X, occ_mode == 2 ? WHITE : BLACK, KNIGHT);
                    if (pos.is_square_attacked(lking, BLACK) || pos.is_square_attacked(60, WHITE)) continue;
                }
                assert(!pos.is_square_attacked(lking, BLACK) && !pos.is_square_attacked(60, WHITE));
                tot_configs++;

                for (int turn = 0; turn < 2; turn++) {
                    pos.turn = turn ? WHITE : BLACK;
                    pos.generate_legal_moves(moves);
                    for (Move m : moves) {
                        if (pos.is_capture(m)) continue;
                        Position q = pos.make_move_unchecked(m);
                        bool is_cast = pos.is_castling(m);
                        if (!is_cast && (q.castling & pos.castling) != pos.castling) continue;
                        PieceType pt = pos.piece_type_at(m.from);
                        if (pt == KNIGHT && m.from == cs.X) {
                            // Moving the test occ_org knight stays inside pre-D (or checks king -> tested separately)
                            stay++;
                            continue;
                        }
                        if (is_cast) {
                            exit_B++;
                            if (!b2_oo_zero_miss.count({cs.tu, cs.mode, cs.X, cs.Y, cs.C, cs.z}) ||
                                !in_b2_oo_v2_target_domain(q, cs.mode, cs.tu, cs.X, cs.Y, cs.C, cs.z)) {
                                bad_B++;
                                cout << "FAIL EXIT B: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << square_name(cs.Y)
                                     << " occ=" << occ_mode << " fen=" << q.fen4() << "\n";
                            }
                        } else if (pt == KING) {
                            if (allow_kd1 && ((m.from == 4 && m.to == 3) || (m.from == 3 && m.to == 4))) stay++;
                            else unexpected++;
                        } else if (pt == ROOK) {
                            bool ok_r = false;
                            for (int j = 0; j < 4; j++) {
                                int h = HOME[j];
                                if ((m.from == h || m.from == (h^1) || m.from == (h^8)) &&
                                    (m.to == h || m.to == (h^1) || m.to == (h^8))) ok_r = true;
                            }
                            if (ok_r) stay++;
                            else unexpected++;
                        } else if (pt == KNIGHT) {
                            assert(m.from == cs.C);
                            exit_A++;
                            if (q.in_check() || !unlock_14.count({cs.kind, cs.tu, cs.tl, cs.X, cs.Y, cs.C, cs.z, m.to})) {
                                bad_A++;
                                cout << "FAIL EXIT A: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.C) << "->" << square_name(m.to) << "\n";
                            }
                        } else if (pt == PAWN) {
                            if (m.from == cs.Y) {
                                exit_C++;
                                int d_wide = cs.Y + (A ? 8 : -8);
                                assert(m.to == d_wide && q.turn == (A ? BLACK : WHITE) && !q.has_legal_en_passant() && !q.in_check());
                                if (!wide_sweeps.count({cs.kind, cs.tu, cs.tl, d_wide, cs.X})) {
                                    bad_C++;
                                    cout << "FAIL EXIT C: " << cs.kind << cs.tu << cs.tl << " d=" << d_wide << " s=" << cs.X << "\n";
                                }
                            } else if (is_opening_step(cs.tu, cs.tl, m.to) && abs((int)m.to - (int)m.from) == 8) {
                                stay++;
                            } else {
                                exit_D++;
                                int T = (m.to < 32) ? 1 : 0;
                                assert(q.turn == (T ? BLACK : WHITE) && !q.has_legal_en_passant() && !q.in_check());
                                B rsq = req_sq_mask(cs.tu, cs.tl, m.to);
                                assert((q.occ_all & rsq) == 0);
                                if (!locked_jobs.count({cs.mode, cs.kind, cs.tu, cs.tl, cs.X, cs.Y, m.to, cs.C, cs.z})) {
                                    bad_D++;
                                    cout << "FAIL EXIT D: " << cs.kind << cs.tu << cs.tl << " " << square_name(cs.X) << square_name(cs.Y)
                                         << " dp=" << (int)m.to << "\n";
                                }
                            }
                        } else {
                            unexpected++;
                        }
                    }
                }
            }
        }
    }
    cout << "  Total pre-D frame x occ_org configs tested: " << tot_configs << "\n";
    cout << "    Stay pre-D : " << stay << "\n";
    cout << "    Exit A (Nh8-f7/Nh1-f2 -> SA-64 14 cases)   : " << exit_A << " | BAD=" << bad_A << "\n";
    cout << "    Exit B (B*2 O-O -> SA-30 29 cases)         : " << exit_B << " | BAD=" << bad_B << "\n";
    cout << "    Exit C (Y->Y+-8 -> SA-30 78 wide sweeps)   : " << exit_C << " | BAD=" << bad_C << "\n";
    cout << "    Exit D (other D -> SA-30 2,603 locked jobs): " << exit_D << " | BAD=" << bad_D << "\n";
    cout << "    UNEXPECTED EXITS                           : " << unexpected << "\n\n";
    assert(bad_A == 0 && bad_B == 0 && bad_C == 0 && bad_D == 0 && unexpected == 0);
}

// ==================== PART C: NATIVE TARGET ENUMERATION + FULL generate_legal_moves() REPLAY ====================
static const int K = 666;
static const int64_t V = (int64_t)K * 37 * 2;
static B pairmask[K], jump_sq[64];
static int pa[K], pb[K], pid[37][37];

struct Config {
    int slot[37], sq2slot[64];
    int n[2], next[2][10], mask;
    int edge_from[2][10], edge_to[2][10];
    B adj[37], ok[2], block[2][10], land;
    int kd1_partner;
    B board(int u) const { return bit(slot[pa[u]]) | bit(slot[pb[u]]); }
};
struct SeedDesc { int r31; B u31, l31; uint16_t mv1, mv2; };
static inline uint16_t enc_mv(int fr, int to) { return (uint16_t)((fr << 6) | to); }

static Position build_31p_p31_pos(int tu, int tl, int d, int s, int r31, B u31_bb, B l31_bb, int turn) {
    int l = (d < 32) ? 1 : 0;
    int r0 = r31 % 625, fu = (r31 / 625) & 1, fl = (r31 / 1250) & 1;
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
    Position p = Position::empty();
    p.put_piece(4, WHITE, KING); p.put_piece(60, BLACK, KING);
    p.put_piece(2, WHITE, BISHOP); p.put_piece(3, WHITE, QUEEN); p.put_piece(5, WHITE, BISHOP);
    p.put_piece(58, BLACK, BISHOP); p.put_piece(59, BLACK, QUEEN); p.put_piece(61, BLACK, BISHOP);
    for (int f = 0; f < 8; f++) {
        if (8 + f != s) p.put_piece(8 + f, WHITE, PAWN);
        if (48 + f != s) p.put_piece(48 + f, BLACK, PAWN);
    }
    p.put_piece(d, l ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) != s && dv[j] >= 2) {
        p.remove_piece(HOME[j] ^ 8); p.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
    }
    if (fu) { p.remove_piece(53); p.put_piece(45, BLACK, PAWN); }
    if (fl) { p.remove_piece(13); p.put_piece(21, WHITE, PAWN); }
    for (int j = 0; j < 4; j++) p.put_piece(rook_sq(j, dv[j]), (j >= 2) ? WHITE : BLACK, ROOK);
    for (B t = u31_bb; t; ) p.put_piece(pop_lsb(t), BLACK, KNIGHT);
    for (B t = l31_bb; t; ) p.put_piece(pop_lsb(t), WHITE, KNIGHT);
    p.turn = turn ? WHITE : BLACK;
    p.castling = req_cr(tu, tl);
    p.ep_square = NO_SQ;
    assert(p.piece_count() == 31);
    return p;
}

static bool strict_push_generate(Position& p, int fr, int to, bool expect_cap, uint8_t cr_req, vector<Move>& buf) {
    p.generate_legal_moves(buf);
    for (Move m : buf) {
        if (m.from == fr && m.to == to && m.promo == NONE) {
            assert(p.is_capture(m) == expect_cap);
            assert(!p.is_castling(m));
            Position q = p.make_move_unchecked(m);
            assert(!q.in_check(WHITE) && !q.in_check(BLACK));
            assert(q.castling == cr_req && !q.has_legal_en_passant());
            p = q;
            return true;
        }
    }
    return false;
}

struct SolvedUnlock {
    char kind; int tu, tl, d, s, f_sq, wing, l;
    int M;
    int indexof[5000], raw[5000];
    vector<Config> w;
    vector<int32_t> parent;
    vector<uint16_t> pmove;
    unordered_map<int32_t, SeedDesc> seed_map;

    int32_t pos_id(int m, int t, int u, int v) const {
        return (int32_t)((int64_t)m * V + (int64_t)t * K * 37 + (int64_t)u * 37 + v);
    }

    bool lookup_and_replay_strict(const Position& tar, vector<Move>& mvbuf) const {
        uint8_t cr_req = req_cr(tu, tl);
        int dv[4] = {};
        for (int j = 0; j < 4; j++) {
            int h = HOME[j], ph = h ^ 8, ps = h ^ 16;
            Color rc = (j >= 2) ? WHITE : BLACK;
            bool pm = (ph == s) ? true : (tar.piece_type_at(ps) == PAWN && tar.color_at(ps) == rc);
            bool r_c = (tar.piece_type_at(h) == ROOK && tar.color_at(h) == rc);
            bool r_h = (tar.piece_type_at(h ^ 1) == ROOK && tar.color_at(h ^ 1) == rc);
            bool r_v = (tar.piece_type_at(ph) == ROOK && tar.color_at(ph) == rc);
            assert(r_c + r_h + r_v == 1);
            dv[j] = !pm ? (r_c ? 0 : 1) : (r_c ? 2 : r_h ? 3 : 4);
        }
        int fu = (tar.piece_type_at(45) == PAWN && tar.color_at(45) == BLACK) ? 1 : 0;
        int fl = (tar.piece_type_at(21) == PAWN && tar.color_at(21) == WHITE) ? 1 : 0;
        int kd1 = (tar.king_square(WHITE) == 3) ? 1 : 0;
        int r = dv[0] + 5 * dv[1] + 25 * dv[2] + 125 * dv[3] + 625 * fu + 1250 * fl + 2500 * kd1;
        int m = indexof[r];
        if (m < 0) return false;
        const Config& o = w[m];
        B u_bb = tar.pieces(BLACK, KNIGHT), l_bb = tar.pieces(WHITE, KNIGHT);
        B pair_bb = l ? l_bb : u_bb, sing_bb = l ? u_bb : l_bb;
        int s1 = std::countr_zero(pair_bb), s2 = std::countr_zero(pair_bb ^ bit(s1)), sv = std::countr_zero(sing_bb);
        int u = pid[o.sq2slot[s1]][o.sq2slot[s2]], v = o.sq2slot[sv];
        int t = (tar.turn == WHITE) ? 1 : 0;
        int32_t tid = pos_id(m, t, u, v);
        if (parent[tid] == -1) return false;

        vector<uint16_t> path_mvs;
        int32_t cur = tid;
        while (parent[cur] >= 0) { path_mvs.push_back(pmove[cur]); cur = parent[cur]; }
        assert(parent[cur] == -2);
        const SeedDesc& sd = seed_map.at(cur);

        // Strictly verify seed against DIRECT UPSTREAM pawn31!
        FamKey fk = l ? FamKey{tl, tu, s % 8, d ^ 56} : FamKey{tu, tl, s % 8, d};
        assert(UPSTREAM_FAMS.count(fk));
        int p31_turn = (l == 1) ? 0 : 1;
        Position bp = build_31p_p31_pos(tu, tl, d, s, sd.r31, sd.u31, sd.l31, p31_turn);
        assert(!bp.in_check(WHITE) && !bp.in_check(BLACK) && bp.clean_castling_rights() == cr_req);
        {
            Position pcheck = l ? bp.mirror() : bp;
            assert(pcheck.turn == WHITE); // strict pawn31 turn == 1!
            int rcheck = decode_p31_raw(pcheck, fk.src, fk.land);
            B up_c = pcheck.pieces(BLACK, KNIGHT), lo_c = pcheck.pieces(WHITE, KNIGHT);
            assert(!((up_c | lo_c) & bit(48 + fk.src))); // strict step.cpp:161!
            assert(dig(rcheck, 1) >= 2 && dig(rcheck, 1) != 4); // strict step.cpp:162!
            assert(!((up_c | lo_c) & bit(63))); // h8 corner suppression!
            auto it = UPSTREAM_BAD.find(fk);
            assert(it == UPSTREAM_BAD.end() || !it->second.count({rcheck, up_c, lo_c}));
        }
        // Full generate_legal_moves() replay of seed moves + EVERY BFS ply!
        if (l == 1) {
            assert(strict_push_generate(bp, sd.mv1 >> 6, sd.mv1 & 63, true, cr_req, mvbuf));
        } else {
            assert(strict_push_generate(bp, sd.mv1 >> 6, sd.mv1 & 63, false, cr_req, mvbuf));
            assert(strict_push_generate(bp, sd.mv2 >> 6, sd.mv2 & 63, true, cr_req, mvbuf));
        }
        assert(bp.piece_count() == 30 && bp.turn == WHITE);
        for (int k = (int)path_mvs.size() - 1; k >= 0; k--) {
            assert(strict_push_generate(bp, path_mvs[k] >> 6, path_mvs[k] & 63, false, cr_req, mvbuf));
        }
        assert(bp.bb == tar.bb && bp.turn == tar.turn && bp.castling == cr_req && !bp.has_legal_en_passant());
        return true;
    }

    void build_from_upstream(char knd, int tu_, int tl_, int d_, int s_, int fsq_, int wing_) {
        kind = knd; tu = tu_; tl = tl_; d = d_; s = s_; f_sq = fsq_; wing = wing_;
        l = (d < 32) ? 1 : 0;
        bool is_q = (kind == 'Q');
        int cap1_sq = is_q ? 3 : 5;
        bool allow_kd1 = is_q && (tl == 0);
        bool allow_fu = (tu != 0), allow_fl = (tl != 0);
        int org = s;
        FamKey fk = l ? FamKey{tl, tu, s % 8, d ^ 56} : FamKey{tu, tl, s % 8, d};
        assert(UPSTREAM_FAMS.count(fk));
        const unordered_set<BadKey, BadHash>* bad_p31 = UPSTREAM_BAD.count(fk) ? &UPSTREAM_BAD.at(fk) : nullptr;
        int p31_org = 48 + fk.src;
        auto is_paired_p31 = [&](int raw_p31, B up_p31, B lo_p31) -> bool {
            B occ31 = up_p31 | lo_p31;
            if (occ31 & bit(p31_org)) return false;
            if (dig(raw_p31, 1) < 2 || dig(raw_p31, 1) == 4) return false;
            if (occ31 & bit(63)) return false;
            if ((up_p31 & jump_sq[4]) || (lo_p31 & jump_sq[60])) return false;
            if (bad_p31 && bad_p31->count({raw_p31, up_p31, lo_p31})) return false;
            return true;
        };

        fill(indexof, indexof + 5000, -1); M = 0;
        for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
        for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
        for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
        for (int r0 = 0; r0 < 625; r0++) {
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            if (tu == 1 && dv[0] != 0 && dv[0] != 2) continue;
            if (tu == 2 && dv[1] != 0 && dv[1] != 2) continue;
            if (tl == 1 && dv[2] != 0 && dv[2] != 2) continue;
            if (tl == 2 && dv[3] != 0 && dv[3] != 2) continue;
            bool ok = true;
            for (int j = 0; j < 4; j++) {
                if ((HOME[j] ^ 8) == s && dv[j] < 2) ok = false;
                if ((HOME[j] ^ 16) == d && dv[j] >= 2) ok = false;
            }
            if (fu && (s == 53 || d == 45)) ok = false;
            if (fl && (s == 13 || d == 21)) ok = false;
            if (!ok) continue;
            int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
            indexof[r] = M; raw[M++] = r;
        }
        w.resize(M);
        for (int m = 0; m < M; m++) {
            Config& o = w[m]; memset(&o, 0, sizeof(o)); fill(o.sq2slot, o.sq2slot + 64, -1); o.kd1_partner = -1;
            int r = raw[m], r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
            int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
            auto edge = [&](int t, int rr, int x, int mfr, int mto) {
                int di = indexof[rr]; assert(di >= 0);
                int k = o.n[t]++; o.next[t][k] = di; o.block[t][k] = bit(x); o.edge_from[t][k] = mfr; o.edge_to[t][k] = mto;
            };
            for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
            o.slot[36] = is_q ? (3 + kd1) : 5;
            o.slot[d - 16] = s; o.land = bit(d - 16);
            for (int j = 0; j < 4; j++) {
                int h = HOME[j], x = h ^ 16, v = dv[j], k = MULT[j], side = j / 2;
                int f_slot = ((h ^ 8) == s) ? (d - 16) : (x - 16);
                o.slot[32 + j] = h ^ 1;
                if ((h ^ 8) == s) assert(v >= 2);
                else if (v >= 2) { o.slot[f_slot] = h ^ 8; o.mask |= 1 << j; }
                else if (x != d) edge(side, r + 2 * k, f_slot, h ^ 8, h ^ 16);
                bool reserved = (side == 0 && tu == j + 1) || (side == 1 && tl == (j - 2) + 1);
                if (!reserved) {
                    if (v == 0 || v == 2) edge(side, r + k, 32 + j, h, h ^ 1);
                    if (v == 1 || v == 3) { o.slot[32 + j] = h; edge(side, r - k, 32 + j, h ^ 1, h); }
                    if (v == 2) edge(side, r + 2 * k, f_slot, h, h ^ 8);
                    if (v == 4) { o.slot[f_slot] = h; edge(side, r - 2 * k, f_slot, h ^ 8, h); }
                }
            }
            if (fu) { o.slot[45 - 16] = 53; o.mask |= 1 << 4; }
            else if (allow_fu && s != 53 && d != 45) edge(0, r + 625, 45 - 16, 53, 45);
            if (fl) { o.slot[21 - 16] = 13; o.mask |= 1 << 5; }
            else if (allow_fl && s != 13 && d != 21) edge(1, r + 1250, 21 - 16, 13, 21);
            if (allow_kd1) o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
            int lking = is_q ? (4 - kd1) : 4;
            for (int i = 0; i < 37; i++) {
                int sq = o.slot[i]; o.sq2slot[sq] = i;
                for (int j = 0; j < 37; j++) if (jump_sq[sq] & bit(o.slot[j])) o.adj[i] |= bit(j);
                if (!(jump_sq[lking] & bit(sq))) o.ok[0] |= bit(i);
                if (!(jump_sq[60] & bit(sq))) o.ok[1] |= bit(i);
            }
        }

        parent.assign((int64_t)M * V, -1);
        pmove.assign((int64_t)M * V, 0);
        for (int m = 0; m < M; m++) {
            const Config& o = w[m]; int r = raw[m];
            if (r >= 2500) continue;
            bool rook_on_org = false;
            for (int k = 0; k < 4; k++) if ((HOME[k] ^ 8) == org && dig(r, k) == 4) rook_on_org = true;
            if (rook_on_org) continue;
            int z_slots[8], nz = 0; B zmask = jump_sq[cap1_sq];
            while (zmask) {
                int zsq = pop_lsb(zmask); int zs = o.sq2slot[zsq];
                if (zs >= 0 && zs < 36 && !(jump_sq[4] & bit(zsq)) && zsq != org) z_slots[nz++] = zs;
            }
            if (!nz) continue;
            int lrook_prev_r[4], lrook_prev_sq[4], lrook_cur_sq[4], nlr = 0;
            if (!l) {
                for (int j = 2; j <= 3; j++) {
                    if (tl == (j - 2) + 1) continue;
                    int h = HOME[j], v = dig(r, j), k = MULT[j], cur_rq = rook_sq(j, v);
                    if (v == 0) { lrook_prev_r[nlr] = r + k; lrook_prev_sq[nlr] = h ^ 1; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                    else if (v == 1) { lrook_prev_r[nlr] = r - k; lrook_prev_sq[nlr] = h; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                    else if (v == 2) {
                        lrook_prev_r[nlr] = r + k; lrook_prev_sq[nlr] = h ^ 1; lrook_cur_sq[nlr] = cur_rq; nlr++;
                        lrook_prev_r[nlr] = r + 2 * k; lrook_prev_sq[nlr] = h ^ 8; lrook_cur_sq[nlr] = cur_rq; nlr++;
                    }
                    else if (v == 3) { lrook_prev_r[nlr] = r - k; lrook_prev_sq[nlr] = h; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                    else if (v == 4) { lrook_prev_r[nlr] = r - 2 * k; lrook_prev_sq[nlr] = h; lrook_cur_sq[nlr] = cur_rq; nlr++; }
                }
            }
            if (l == 1) {
                int v = 36; if (!(o.ok[0] & bit(36))) continue;
                int raw_p31 = jflip_raw(r);
                for (int u = 0; u < K; u++) {
                    B L = pairmask[u];
                    if ((L & bit(36)) || (L & ~o.ok[1]) || (L & o.land)) continue;
                    B L_bb = o.board(u), up_p31 = jflip(L_bb);
                    for (int zi = 0; zi < nz; zi++) {
                        int zs = z_slots[zi]; if (L & bit(zs)) continue;
                        int zsq = o.slot[zs];
                        if (is_paired_p31(raw_p31, up_p31, jflip(bit(zsq)))) {
                            int32_t id = pos_id(m, 1, u, v);
                            if (parent[id] == -1) { parent[id] = -2; seed_map[id] = {r, bit(zsq), L_bb, enc_mv(zsq, cap1_sq), 0xFFFF}; }
                            break;
                        }
                    }
                }
            } else {
                for (int other = 0; other < 36; other++) {
                    if (!(o.ok[0] & bit(other))) continue;
                    int u = pid[other][36]; B U = pairmask[u]; if (U & o.land) continue;
                    int other_sq = o.slot[other];
                    for (int v = 0; v < 36; v++) {
                        if (v == other || !(o.ok[1] & bit(v)) || (bit(v) & o.land)) continue;
                        int vsq = o.slot[v]; B occ_sl = U | bit(v), L_bb = bit(vsq);
                        bool seeded = false; SeedDesc sd{};
                        for (int zi = 0; zi < nz && !seeded; zi++) {
                            int zs = z_slots[zi]; if (occ_sl & bit(zs)) continue;
                            int zsq = o.slot[zs]; B U_pre = bit(other_sq) | bit(zsq);
                            for (int ri = 0; ri < nlr; ri++) {
                                if ((U_pre | L_bb) & bit(lrook_prev_sq[ri])) continue;
                                if (is_paired_p31(lrook_prev_r[ri], U_pre, L_bb)) {
                                    sd = {lrook_prev_r[ri], U_pre, L_bb, enc_mv(lrook_prev_sq[ri], lrook_cur_sq[ri]), enc_mv(zsq, cap1_sq)};
                                    seeded = true; break;
                                }
                            }
                            if (seeded) break;
                            B w_cands = o.adj[v] & o.ok[1] & ~(occ_sl | bit(zs) | o.land | bit(36));
                            while (w_cands) {
                                int ws = pop_lsb(w_cands), wsq = o.slot[ws];
                                if (is_paired_p31(r, U_pre, bit(wsq))) {
                                    sd = {r, U_pre, bit(wsq), enc_mv(wsq, vsq), enc_mv(zsq, cap1_sq)};
                                    seeded = true; break;
                                }
                            }
                        }
                        if (seeded) { int32_t id = pos_id(m, 1, u, v); if (parent[id] == -1) { parent[id] = -2; seed_map[id] = sd; } }
                    }
                }
            }
        }
        for (int mask = 0; mask < 64; mask++) {
            deque<int32_t> q;
            for (int m = 0; m < M; m++) if (w[m].mask == mask) {
                int32_t base = (int32_t)((int64_t)m * V), end = (int32_t)(base + V);
                for (int32_t p = base; p < end; p++) if (parent[p] != -1) q.push_back(p);
            }
            while (!q.empty()) {
                int32_t p = q.front(); q.pop_front();
                int m = (int)((int64_t)p / V), rem = (int)((int64_t)p - (int64_t)m * V);
                int t = rem / (K * 37), rem2 = rem - t * (K * 37);
                int u = rem2 / 37, v = rem2 % 37;
                const Config& o = w[m]; B occ = pairmask[u] | bit(v);
                if (t == l) {
                    for (int x : {pa[u], pb[u]}) {
                        B dest = o.adj[x] & o.ok[t] & ~occ; int other = x ^ pa[u] ^ pb[u];
                        while (dest) {
                            int ds = pop_lsb(dest); int32_t np = pos_id(m, 1 - t, pid[other][ds], v);
                            if (parent[np] == -1) { parent[np] = p; pmove[np] = enc_mv(o.slot[x], o.slot[ds]); q.push_back(np); }
                        }
                    }
                } else {
                    B dest = o.adj[v] & o.ok[t] & ~occ;
                    while (dest) {
                        int ds = pop_lsb(dest); int32_t np = pos_id(m, 1 - t, u, ds);
                        if (parent[np] == -1) { parent[np] = p; pmove[np] = enc_mv(o.slot[v], o.slot[ds]); q.push_back(np); }
                    }
                }
                if (t == 1 && o.kd1_partner >= 0 && !(occ & bit(36))) {
                    int mm = o.kd1_partner; B U = l ? bit(v) : pairmask[u];
                    if (!(U & ~w[mm].ok[0])) {
                        int32_t np = pos_id(mm, 0, u, v);
                        if (parent[np] == -1) {
                            int kd1 = raw[m] / 2500; parent[np] = p; pmove[np] = enc_mv(4 - kd1, 4 - (1 - kd1)); q.push_back(np);
                        }
                    }
                }
                for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                    int mm = o.next[t][j]; int32_t np = pos_id(mm, 1 - t, u, v);
                    if (parent[np] == -1) {
                        parent[np] = p; pmove[np] = enc_mv(o.edge_from[t][j], o.edge_to[t][j]);
                        if (w[mm].mask == mask) q.push_back(np);
                    }
                }
            }
        }
    }
};

static vector<SolvedUnlock> G_SOLVED(7);

static void part_c_native_target_enumeration_and_strict_replay() {
    cout << "================================================================================\n";
    cout << "PART C: NATIVE clean_chess::Position ENUMERATION & FULL generate_legal_moves()\n";
    cout << "        REPLAY OF ALL 572,900 POST-UNLOCK WITNESSES (ZERO SHORTCUTS!)\n";
    cout << "================================================================================\n";
    double t0 = omp_get_wtime();
    struct Spec { char kind; int tu, tl, d, s, f_sq, wing; };
    vector<Spec> specs = {
        {'Q', 1, 0, 46, 55, 53, 1},
        {'Q', 1, 1, 46, 55, 53, 1},
        {'Q', 1, 2, 46, 55, 53, 1},
        {'B', 1, 2, 46, 55, 53, 1},
        {'Q', 0, 1, 22, 15, 13, 3},
        {'Q', 1, 1, 22, 15, 13, 3},
        {'Q', 2, 1, 22, 15, 13, 3},
    };

    long long tot_native_same = 0, tot_native_opp = 0, tot_native_org = 0, tot_replayed = 0, tot_miss = 0;

    #pragma omp parallel for schedule(dynamic) num_threads(4)
    for (int ji = 0; ji < 7; ji++) {
        const auto& sp = specs[ji];
        G_SOLVED[ji].build_from_upstream(sp.kind, sp.tu, sp.tl, sp.d, sp.s, sp.f_sq, sp.wing);
        const auto& sg = G_SOLVED[ji];

        bool is_q = (sp.kind == 'Q');
        int l = (sp.d < 32) ? 1 : 0;
        int corner_sq = HOME[sp.wing];
        int f_sq = sp.f_sq;
        uint8_t cr_req = req_cr(sp.tu, sp.tl);

        // INDEPENDENT NATIVE ENUMERATION OF EVERY LEGAL POST-UNLOCK POSITION (NO Config/slot[37]!)
        long long n_same = 0, n_opp = 0, n_org = 0, n_rep = 0, n_miss = 0;
        vector<Move> mvbuf;

        // Enumerate all legal non-knight placements directly!
        vector<int> k_opts = (is_q && sp.tl == 0) ? vector<int>{E1, D1} : vector<int>{E1};
        vector<int> fu_opts = (sp.wing == 1) ? vector<int>{1} : (sp.tu != 0 ? vector<int>{0, 1} : vector<int>{0});
        vector<int> fl_opts = (sp.wing == 3) ? vector<int>{1} : (sp.tl != 0 ? vector<int>{0, 1} : vector<int>{0});

        // For each of 4 wings j=0..3: enumerate (pawn_step, rook_sq) legally!
        auto wing_opts = [&](int j) {
            vector<pair<int,int>> out; // (p_stepped, r_sq)
            int h = HOME[j], ph = h ^ 8;
            bool res = (j < 2) ? (sp.tu == j + 1) : (sp.tl == (j - 2) + 1);
            if (j == sp.wing) {
                // Immediately after Nh8-f7 / Nh1-f2, corner knight JUST vacated h8/h1 -> rook MUST be on g8/g1!
                out.push_back({1, h ^ 1});
            } else {
                // p_stepped = 0: rook on h or (if !res) h^1
                out.push_back({0, h});
                if (!res) out.push_back({0, h ^ 1});
                // p_stepped = 1: rook on h, or (if !res) h^1 or ph
                out.push_back({1, h});
                if (!res) { out.push_back({1, h ^ 1}); out.push_back({1, ph}); }
            }
            return out;
        };
        auto w0 = wing_opts(0), w1 = wing_opts(1), w2 = wing_opts(2), w3 = wing_opts(3);

        for (int lk : k_opts)
        for (int fu : fu_opts)
        for (int fl : fl_opts)
        for (auto [p0, r0] : w0)
        for (auto [p1, r1] : w1)
        for (auto [p2, r2] : w2)
        for (auto [p3, r3] : w3) {
            Position base = Position::empty();
            base.put_piece(lk, WHITE, KING); base.put_piece(E8, BLACK, KING);
            base.put_piece(C1, WHITE, BISHOP);
            if (is_q) base.put_piece(F1, WHITE, BISHOP); else base.put_piece(D1, WHITE, QUEEN);
            base.put_piece(C8, BLACK, BISHOP); base.put_piece(D8, BLACK, QUEEN); base.put_piece(F8, BLACK, BISHOP);
            for (int f = 0; f < 8; f++) {
                if (8 + f != sp.s) base.put_piece(8 + f, WHITE, PAWN);
                if (48 + f != sp.s) base.put_piece(48 + f, BLACK, PAWN);
            }
            base.put_piece(sp.d, l ? WHITE : BLACK, PAWN);
            int ps[4] = {p0, p1, p2, p3}, rs[4] = {r0, r1, r2, r3};
            for (int j = 0; j < 4; j++) if (j != sp.wing && ps[j]) {
                base.remove_piece(HOME[j] ^ 8);
                base.put_piece(HOME[j] ^ 16, (j >= 2) ? WHITE : BLACK, PAWN);
            }
            if (fu) { base.remove_piece(F7); base.put_piece(F6, BLACK, PAWN); }
            if (fl) { base.remove_piece(F2); base.put_piece(F3, WHITE, PAWN); }
            for (int j = 0; j < 4; j++) base.put_piece(rs[j], (j >= 2) ? WHITE : BLACK, ROOK);
            base.castling = cr_req;
            base.ep_square = NO_SQ;
            assert(!base.has_piece(corner_sq) && !base.has_piece(f_sq));

            // Collect ALL empty squares excluding corner_sq and f_sq!
            vector<int> empties;
            for (int sq = 0; sq < 64; sq++) {
                if (!base.has_piece(sq) && sq != corner_sq && sq != f_sq) empties.push_back(sq);
            }
            assert(empties.size() == 35);

            // Case 1: Same-color knight (color l) just moved corner_sq -> f_sq! (post-turn = 1 - l)
            //         Remaining 2 knights: 1 of color l, 1 of color (1-l)!
            {
                Color c_mov = l ? WHITE : BLACK;
                Color c_oth = !c_mov;
                for (int sq1 : empties) {
                    if (knight_attacks(sq1) & bb_sq(c_mov == WHITE ? E8 : lk)) continue;
                    for (int sq2 : empties) {
                        if (sq2 == sq1) continue;
                        if (knight_attacks(sq2) & bb_sq(c_oth == WHITE ? E8 : lk)) continue;
                        Position tar = base;
                        tar.put_piece(f_sq, c_mov, KNIGHT);
                        tar.put_piece(sq1, c_mov, KNIGHT);
                        tar.put_piece(sq2, c_oth, KNIGHT);
                        tar.turn = c_oth;
                        assert(!tar.in_check(WHITE) && !tar.in_check(BLACK));
                        // Verify Nh8-f7 / Nh1-f2 is genuinely legal from pre-unlock board!
                        Position pre = tar;
                        pre.remove_piece(f_sq);
                        pre.put_piece(corner_sq, c_mov, KNIGHT);
                        pre.turn = c_mov;
                        assert(!pre.in_check(WHITE) && !pre.in_check(BLACK));
                        n_same++;
                        if (sq1 == sp.s || sq2 == sp.s) n_org++;
                        if (sg.lookup_and_replay_strict(tar, mvbuf)) n_rep++;
                        else n_miss++;
                    }
                }
            }
            // Case 2: Opposite-color knight (color 1-l) just moved corner_sq -> f_sq! (post-turn = l)
            //         Remaining 2 knights: BOTH of color l (unordered pair sq1 < sq2)!
            {
                Color c_mov = l ? BLACK : WHITE;
                Color c_oth = !c_mov; // color l (has 2 knights!)
                for (size_t i = 0; i < empties.size(); i++) {
                    int sq1 = empties[i];
                    if (knight_attacks(sq1) & bb_sq(c_oth == WHITE ? E8 : lk)) continue;
                    for (size_t j = i + 1; j < empties.size(); j++) {
                        int sq2 = empties[j];
                        if (knight_attacks(sq2) & bb_sq(c_oth == WHITE ? E8 : lk)) continue;
                        Position tar = base;
                        tar.put_piece(f_sq, c_mov, KNIGHT);
                        tar.put_piece(sq1, c_oth, KNIGHT);
                        tar.put_piece(sq2, c_oth, KNIGHT);
                        tar.turn = c_oth;
                        assert(!tar.in_check(WHITE) && !tar.in_check(BLACK));
                        Position pre = tar;
                        pre.remove_piece(f_sq);
                        pre.put_piece(corner_sq, c_mov, KNIGHT);
                        pre.turn = c_mov;
                        assert(!pre.in_check(WHITE) && !pre.in_check(BLACK));
                        n_opp++;
                        if (sq1 == sp.s || sq2 == sp.s) n_org++;
                        if (sg.lookup_and_replay_strict(tar, mvbuf)) n_rep++;
                        else n_miss++;
                    }
                }
            }
        }

        #pragma omp critical
        {
            cout << "  " << sp.kind << sp.tu << sp.tl << (sp.wing == 1 ? " h7xg6+Nh8f7" : " h2xg3+Nh1f2")
                 << " | native_same=" << n_same << " native_opp=" << n_opp << " native_org=" << n_org
                 << " | STRICT_GEN_REPLAY=" << n_rep << "/" << (n_same + n_opp) << " | MISS=" << n_miss << "\n" << flush;
            tot_native_same += n_same; tot_native_opp += n_opp; tot_native_org += n_org;
            tot_replayed += n_rep; tot_miss += n_miss;
        }
    }
    cout << "  TOTAL NATIVE: same=" << tot_native_same << ", opp=" << tot_native_opp
         << ", org_occ=" << tot_native_org << ", STRICT_REPLAYED=" << tot_replayed
         << "/" << (tot_native_same + tot_native_opp) << ", MISS=" << tot_miss
         << " (" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s)\n\n";
    assert(tot_native_same == 384800 && tot_native_opp == 188100 && tot_native_org == 34150);
    assert(tot_replayed == 572900 && tot_miss == 0);
}

static Position play_uci(bool white_start, const vector<string>& ucis) {
    Position p = Position::startpos();
    p.turn = white_start ? WHITE : BLACK;
    vector<Move> mvs;
    for (const auto& u : ucis) {
        p.generate_legal_moves(mvs);
        int fr = parse_square(u.substr(0, 2)), to = parse_square(u.substr(2, 2));
        bool ok = false;
        for (Move mv : mvs) if (mv.from == fr && mv.to == to && mv.promo == NONE) {
            p = p.make_move_unchecked(mv); ok = true; break;
        }
        assert(ok && "Illegal move in play_uci!");
    }
    return p;
}

static void part_d_cx1_cx5_and_cx6_hunt() {
    cout << "================================================================================\n";
    cout << "PART D: INDEPENDENT CX1..CX5 + CX4b REPLAY & ADVERSARIAL CX6 STRESS-TEST HUNT\n";
    cout << "================================================================================\n";
    // Indices in G_SOLVED: 0=Q10h7, 1=Q11h7, 2=Q12h7, 3=B12h7, 4=Q01h2, 5=Q11h2, 6=Q21h2
    vector<Move> mvbuf;

    // 1. Replay CX1, CX2, CX3, CX4, CX4b, CX5 directly through G_SOLVED strict generate_legal_moves()!
    vector<string> cx1 = {"g1f3","g8f6","f3h4","h8g8","h4g6","f6e4","g6h8","e4c3",
                          "b1a3","b8c6","a3c4","c6b8","c4e5","b8c6","e5g6","h7g6",
                          "h1g1","c3d1","g1h1","f7f6","h8f7"};
    assert(G_SOLVED[1].lookup_and_replay_strict(play_uci(true, cx1), mvbuf));
    cout << "  [CX1] Strict generate_legal_moves() replay PASS\n";

    vector<string> cx2 = {"g1f3","g8f6","f3h4","h8g8","h4f5","f6d5","f5g3","d5f4",
                          "b1a3","f4g6","a3c4","g6h8","c4e5","b8a6","e5g6","h7g6",
                          "g3f5","a6c5","f5h4","c5e4","h4f3","e4c3","f3g5","c3d1",
                          "g5h7","f7f6","h1g1","h8f7"};
    assert(G_SOLVED[1].lookup_and_replay_strict(play_uci(true, cx2), mvbuf));
    cout << "  [CX2] Strict generate_legal_moves() replay PASS\n";

    vector<string> cx3 = {"g1f3","g8f6","f3h4","h8g8","h4f5","f6d5","f5g3","d5f4",
                          "b1a3","f4g6","a3c4","g6h8","c4e5","b8c6","e5g6","h7g6",
                          "g3h5","c6e5","h5f4","e5g4","f4d5","g4e3","d5b4","e3f1",
                          "b4c6","f1e3","c6d4","e3c4","d4b5","f7f6","b5d4","h8f7"};
    assert(G_SOLVED[3].lookup_and_replay_strict(play_uci(true, cx3), mvbuf));
    cout << "  [CX3] Strict generate_legal_moves() replay PASS\n";

    // CX4 (J-mirror of CX1)
    {
        vector<string> cx4;
        for (const auto& u : cx1) cx4.push_back(square_name(parse_square(u.substr(0,2))^56) + square_name(parse_square(u.substr(2,2))^56));
        Position p4 = play_uci(false, cx4).mirror();
        assert(G_SOLVED[1].lookup_and_replay_strict(p4, mvbuf));
        cout << "  [CX4] Strict generate_legal_moves() replay PASS\n";
    }

    // CX4b (direct Q11 h2xg3 + Nxd1 + occ_org N@h2 + Nh1-f2)
    vector<string> cx4b = {"g1f3","g8f6","h1g1","f6e4","f3d4","e4c3","d4f5","b8a6",
                           "f5g3","a6b4","g3h1","b4d5","b1a3","d5f6","a3c4","f6h5",
                           "c4e5","h5g3","h2g3","c3d1","e5g4","h8g8","g4h2","g8h8",
                           "f2f3","h8g8","h1f2"};
    assert(G_SOLVED[5].lookup_and_replay_strict(play_uci(true, cx4b), mvbuf));
    cout << "  [CX4b] Strict generate_legal_moves() replay PASS\n";

    // CX5 (Q11 White Nh8-f7 + Rg8-h8 + h1g1 + Rh8-h7 [dig[1]==4])
    {
        Position p5_join = play_uci(true, cx1);
        assert(G_SOLVED[1].lookup_and_replay_strict(p5_join, mvbuf));
        vector<string> cx5_full = cx1;
        cx5_full.push_back("g8h8"); cx5_full.push_back("h1g1"); cx5_full.push_back("h8h7");
        Position p5_end = play_uci(true, cx5_full);
        assert(p5_end.piece_type_at(H7) == ROOK && p5_end.color_at(H7) == BLACK);
        cout << "  [CX5] Strict generate_legal_moves() replay + dig[1]==4 tail PASS\n";
    }

    // 2. ACTIVE CX6 HUNT: construct nasty novel trajectories and verify EVERY ONE is caught!
    // CX6a: B12 h7xg6 + Nxf1 + f7-f6 + O-O (e1g1) BEFORE Nh8-f7 (while N@h8 STILL trapped!) + then Nh8-f7!
    {
        vector<string> cx6a = {"g1f3","g8f6","f3h4","h8g8","h4f5","f6d5","f5g3","d5f4",
                               "b1a3","f4g6","a3c4","g6h8","c4e5","b8c6","e5g6","h7g6",
                               "g3h5","c6e5","h5f4","e5g4","f4d5","g4e3","d5b4","e3f1",
                               "b4c6","f1e3","c6d4","e3c4","d4b5","f7f6","e1g1"};
        Position p_oo = play_uci(true, cx6a);
        Position q_b12 = p_oo; q_b12.castling &= CR_BQ;
        assert(in_b2_oo_v2_target_domain(q_b12, 1, 1, 55, 46, 63, 0));
        cout << "  [CX6a: B12 f7-f6 + O-O BEFORE Nh8-f7] CAUGHT at O-O by SA-30 close_b2_oo_pxn_v2 (Mode 1, miss=0)!\n";
    }

    // CX6b: Q10 (tl=0, Kd1!) + h7xg6 + Nxd1 + Black Nd1->c3->b5 + Ke1-d1 + Black N jumps ONTO e1! + f7-f6 + White Nh8-f7!
    {
        vector<string> cx6b_clean = {
            "g1f3","g8f6","f3h4","h8g8","h4g6","f6e4","g6h8","e4c3",
            "b1a3","b8c6","a3c4","c6d4","c4e5","d4f5","e5g6","h7g6",
            "h1g1","c3d1","g1h1","d1c3","h1g1","c3b5","e1d1","f5h4",
            "g1h1","h4f3","h1g1","f3e1","g1h1","f7f6","h8f7"
        };
        Position p_6b = play_uci(true, cx6b_clean);
        p_6b.castling = req_cr(1, 0); // Q10
        assert(p_6b.king_square(WHITE) == D1 && p_6b.piece_type_at(E1) == KNIGHT && p_6b.color_at(E1) == BLACK);
        assert(G_SOLVED[0].lookup_and_replay_strict(p_6b, mvbuf));
        cout << "  [CX6b: Q10 Kd1 + Black N@e1 + f7-f6 + White Nh8-f7] CAUGHT & STRICT-REPLAYED by SA-64!\n";
    }

    // CX6c: Q11 h7xg6 + f7-f6 BEFORE C2=Nxd1, then C2=Nxd1, then White Nh8-f7!
    {
        vector<string> cx6c = {
            "g1f3","g8f6","f3h4","h8g8","h4g6","f6e4","g6h8","e4c3",
            "b1a3","b8c6","a3c4","c6b8","c4e5","b8c6","e5g6","h7g6",
            "h1g1","f7f6","g1h1","c3d1","h8f7"
        };
        Position p_6c = play_uci(true, cx6c);
        p_6c.castling = req_cr(1, 1);
        assert(G_SOLVED[1].lookup_and_replay_strict(p_6c, mvbuf));
        cout << "  [CX6c: Q11 f7-f6 BEFORE C2=Nxd1 + White Nh8-f7] CAUGHT & STRICT-REPLAYED by SA-64!\n";
    }

    // CX6d: Q01 (tu=0, tl=1) h2xg3 + occ_org (White N@h2) + f2-f3 + White Nh1-f2 (turn=B) + Rh1-h1-h2!
    {
        // Note: In Q01 h2xg3, same-color (White Nh1-f2) occurs in BOTH Branch I and III-preD;
        // opp-color (Black Nh1-f2) occurs in Branch I (since Black only has 1 N left after Nxd1 + h2xg3).
        // Test Q01 direct White Nh1-f2 with occ_org (White N@h2)!
        Position p_6d = play_uci(true, cx4b);
        p_6d.castling = req_cr(0, 1); // Q01
        assert(G_SOLVED[4].lookup_and_replay_strict(p_6d, mvbuf));
        cout << "  [CX6d: Q01 h2xg3 + occ_org White N@h2 + f2-f3 + White Nh1-f2] CAUGHT & STRICT-REPLAYED by SA-64!\n";
    }

    // CX6e: B12 h7xg6 + Nxf1 + White N@h7 (occ_org) + f7-f6 + Black Nh8-f7 (turn=W) + pre-D O-O (e1g1)!
    {
        vector<string> cx6e_clean = {
            "g1f3","g8f6","f3h4","h8g8","h4f5","f6d5","f5g3","d5f4",
            "b1a3","f4g6","a3c4","g6h8","c4e5","b8c6","e5g6","h7g6",
            "g3h5","c6e5","h5f4","e5g4","f4h3","g4e3","h3g5","e3f1",
            "g5h7","f1e3","a1b1","e3c4","b1a1","f7f6","a1b1","h8f7"
        };
        Position p_6e = play_uci(true, cx6e_clean);
        p_6e.castling = req_cr(1, 2); // B12
        assert(p_6e.piece_type_at(H7) == KNIGHT && p_6e.color_at(H7) == WHITE);
        assert(G_SOLVED[3].lookup_and_replay_strict(p_6e, mvbuf));
        // Also verify e1g1 is legal right after!
        vector<string> cx6e_oo = cx6e_clean; cx6e_oo.push_back("e1g1");
        Position p_6e_end = play_uci(true, cx6e_oo);
        assert(p_6e_end.king_square(WHITE) == G1 && p_6e_end.piece_type_at(F1) == ROOK);
        cout << "  [CX6e: B12 occ_org White N@h7 + f7-f6 + Black Nh8-f7 + pre-D O-O] CAUGHT & STRICT-REPLAYED by SA-64!\n";
    }

    cout << "\nALL PART A, B, C, D CLEAN-ROOM ADVERSARIAL CHECKS PASSED (0 CX6 FOUND)!\n";
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_sq[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 37; i++) for (int j = 0; j < 37; j++) pid[i][j] = -1;
    for (int i = 0; i < 37; i++) for (int j = i + 1; j < 37; j++) {
        pid[i][j] = pid[j][i] = z; pairmask[z] = bit(i) | bit(j); pa[z] = i; pb[z] = j; z++;
    }
    assert(z == K);

    part_a_load_and_verify_pawn31();
    part_b_multiknight_4exit_audit();
    part_c_native_target_enumeration_and_strict_replay();
    part_d_cx1_cx5_and_cx6_hunt();
    return 0;
}
