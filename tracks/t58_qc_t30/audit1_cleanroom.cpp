// SA-58 Audit 1: 100% Clean-Room C++20 Verification using clean_chess.hpp (ZERO python-chess!)
// Verifies:
//   1A. ALL 15,136 Part-1 full FIDE games + ALL 85 exhaustive depth-<=3 Part-1 trees (7,205 leaves + 334 FC2)
//   1B. ALL 96 Part-2 qxp extra-seed full FIDE games (exact single end_turn, exact r/bu/bv, 0 EP, 0 draws)
//   1C. ALL 40 Part-3 locked_last20 full FIDE games
//   1D. ALL 940 smothered mates in locked_smothered_audit.txt
//   1E. ALL 9,296 locked_final_1056.cert s5 witnesses + 3,820 direct 2-ply s5 witnesses + ALL 1,066 locked_residuals_open.err states
//       (strict s5/plus.cpp:56 edge-D digit>=2 check, req_sq_mask, 0 EP, AND exhaustive legal-move audit including O-O!)

#ifdef NDEBUG
#error Enable assertions
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <unordered_set>
using namespace std;
using namespace clean_chess;

static const string T30 = "/Users/computer/checkmate-work/tracks/t30_branchI_close/";
static const string T07 = "/Users/computer/checkmate-work/tracks/t07_30p_14to16/";
static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};

static vector<string> split_ws(const string& s) {
    vector<string> out;
    istringstream iss(s);
    string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

static vector<string> split_pipe(const string& s) {
    vector<string> out;
    size_t pos = 0;
    while (true) {
        size_t p = s.find(" | ", pos);
        if (p == string::npos) { out.push_back(s.substr(pos)); break; }
        out.push_back(s.substr(pos, p - pos));
        pos = p + 3;
    }
    return out;
}

static uint8_t req_cr(int tu, int tl) {
    uint8_t cr = CR_NONE;
    if (tu == 1) cr |= CR_BQ;
    if (tu == 2) cr |= CR_BK;
    if (tl == 1) cr |= CR_WQ;
    if (tl == 2) cr |= CR_WK;
    return cr;
}

static int rook_sq(int j, int v) {
    return HOME[j] ^ (v == 4 ? 8 : (v == 1 || v == 3) ? 1 : 0);
}

static bool is_opening_step(int tu, int tl, int dp) {
    int T = (dp < 32) ? 1 : 0;
    int S = (T ? 8 : 48) + dp % 8;
    int t_side = T ? tl : tu;
    return abs(dp - S) == 8 && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
}

static uint64_t req_sq_mask(int tu, int tl, int dp) {
    int T = (dp < 32) ? 1 : 0;
    int S = (T ? 8 : 48) + dp % 8;
    int t_side = T ? tl : tu;
    bool split = (abs(dp - S) == 16) && (S % 8 == 0 || S % 8 == 7 || (S % 8 == 5 && t_side != 0));
    if (abs(dp - S) == 8) return bb_sq(S);
    int mid = (S + dp) / 2;
    return split ? bb_sq(mid) : (bb_sq(S) | bb_sq(mid));
}

struct ReplayRes {
    Position pos;
    int caps = 0;
    uint16_t max_hm = 0;
    int max_rep = 1;
};

static ReplayRes replay_full_fide(Color starter, const vector<string>& ucis) {
    Position start = Position::startpos();
    start.turn = starter;
    Game g(start);
    int caps = 0;
    for (const string& u : ucis) {
        Move m = Move::from_uci(u);
        if (!g.pos.is_legal(m)) {
            throw runtime_error("Illegal move " + u + " in " + g.pos.fen());
        }
        if (g.pos.is_capture(m)) caps++;
        g.push(m);
        if (g.pos.is_seventyfive_moves()) throw runtime_error("75-move draw at " + u);
        if (g.is_fivefold_repetition()) throw runtime_error("5-fold rep draw at " + u);
    }
    return {g.pos, caps, g.max_clock_seen, g.max_rep_seen};
}

// ============================================================================
// 1A: Part 1 — 448 distinct I-postD PxN (363 Depth-0 + 85 Trees = 15,136 games)
// ============================================================================
static void audit_part1() {
    cout << "=== 1A: Clean-room Part 1 (448 I-postD PxN, 15,136 FIDE games, 85 trees) ===\n";
    unordered_set<string> solved_599;
    {
        ifstream in(T07 + "i_postd_599_s5.cert");
        assert(in);
        string ln;
        while (getline(in, ln)) if (!ln.empty()) solved_599.insert(split_pipe(ln)[0]);
    }
    assert(solved_599.size() == 151);

    unordered_map<string, string> distinct_open;
    {
        ifstream in(T07 + "i_postd_small.txt");
        assert(in);
        string ln;
        int n = 0;
        while (getline(in, ln)) if (!ln.empty()) {
            n++;
            auto p = split_pipe(ln);
            if (!solved_599.count(p[0])) {
                assert(!distinct_open.count(p[0]));
                distinct_open[p[0]] = p[1];
            }
        }
        assert(n == 599 && distinct_open.size() == 448);
    }

    unordered_set<string> covered;
    uint16_t max_hm = 0;
    int max_rep = 1;
    int d0_games = 0;

    for (auto [fname, exp_n] : vector<pair<string,int>>{{"ipostd_depth0_paths.txt", 348}, {"ipostd_extra_d0.txt", 15}}) {
        ifstream in(T30 + fname);
        assert(in);
        string ln;
        int cnt = 0;
        while (getline(in, ln)) if (!ln.empty()) {
            cnt++;
            auto p = split_pipe(ln);
            assert(p.size() == 4);
            const string& fk = p[0];
            assert(distinct_open.count(fk) && !covered.count(fk));
            Position tar = Position::from_fen(fk + " 0 1");
            assert(tar.piece_count() == 30 && tar.is_valid());
            assert(!tar.has_legal_en_passant());
            for (int st = 0; st < 2; st++) {
                // st==0 -> WHITE (p[2]), st==1 -> BLACK (p[3])
                Color starter = (st == 0) ? WHITE : BLACK;
                auto rr = replay_full_fide(starter, split_ws(p[2 + st]));
                assert(rr.caps == 2);
                assert(rr.pos.board_fen() == tar.board_fen());
                assert(rr.pos.turn == tar.turn);
                assert((rr.pos.castling & tar.castling) == tar.castling);
                assert(!rr.pos.has_legal_en_passant());
                max_hm = max(max_hm, rr.max_hm);
                max_rep = max(max_rep, rr.max_rep);
                d0_games++;
            }
            covered.insert(fk);
        }
        assert(cnt == exp_n);
    }

    // Parse 85 trees
    struct LeafRec { string kind; Color st; vector<string> mvs; };
    struct TreeRec { string fk, meta; Color root_st; vector<string> root_mvs; map<string, LeafRec> leaves; };
    vector<TreeRec> trees;
    {
        ifstream in(T30 + "ipostd_tree_cert.txt");
        assert(in);
        string ln;
        while (getline(in, ln)) if (!ln.empty()) {
            auto p = split_pipe(ln);
            if (p[0] == "ROOT") {
                TreeRec tr;
                tr.fk = p[1]; tr.meta = p[2];
                tr.root_st = (stoi(p[3]) == 1) ? WHITE : BLACK;
                tr.root_mvs = split_ws(p[4]);
                trees.push_back(move(tr));
            } else if (p[0] == "LEAF") {
                assert(!trees.empty());
                LeafRec lr;
                lr.kind = p[1];
                if (lr.kind != "FC2") {
                    lr.st = (stoi(p[3]) == 1) ? WHITE : BLACK;
                    lr.mvs = split_ws(p[4]);
                }
                assert(!trees.back().leaves.count(p[2]));
                trees.back().leaves[p[2]] = move(lr);
            } else {
                assert(false && "Unknown line in ipostd_tree_cert.txt");
            }
        }
    }
    assert(trees.size() == 85);

    int leaf_games = 0, fc2_count = 0, oo_nodes = 0, ep_leaves = 0;
    map<string, int> by_kind;
    for (const auto& tr : trees) {
        assert(distinct_open.count(tr.fk) && !covered.count(tr.fk));
        Position tar = Position::from_fen(tr.fk + " 0 1");
        assert(tar.piece_count() == 30 && tar.is_valid());
        uint8_t req = tar.castling;

        auto rroot = replay_full_fide(tr.root_st, tr.root_mvs);
        assert(rroot.caps == 2 && rroot.pos.board_fen() == tar.board_fen() && rroot.pos.turn == tar.turn);
        assert((rroot.pos.castling & req) == req && !rroot.pos.has_legal_en_passant());
        max_hm = max(max_hm, rroot.max_hm);
        max_rep = max(max_rep, rroot.max_rep);

        Color opp_st = !tr.root_st;
        set<string> used;

        function<void(const Position&, const vector<string>&, int, uint8_t)> walk =
            [&](const Position& b, const vector<string>& path, int depth, uint8_t cur_req) {
                assert(depth <= 3);
                string pkey;
                for (size_t i = 0; i < path.size(); i++) {
                    if (i) pkey.push_back(' ');
                    pkey += path[i];
                }
                auto it = tr.leaves.find(pkey);
                if (it != tr.leaves.end()) {
                    used.insert(pkey);
                    const auto& lr = it->second;
                    if (lr.kind == "FC2") {
                        assert(b.in_check() && !b.is_checkmate());
                        for (Move n : b.legal_moves()) {
                            if (b.is_capture(n)) continue;
                            Position q = b.make_move_unchecked(n);
                            assert((q.castling & cur_req) != cur_req);
                        }
                        fc2_count++;
                        return;
                    }
                    assert(lr.st == opp_st);
                    if (b.has_legal_en_passant()) ep_leaves++;
                    auto rleaf = replay_full_fide(opp_st, lr.mvs);
                    assert(rleaf.caps == 2 && rleaf.pos.board_fen() == b.board_fen() && rleaf.pos.turn == b.turn);
                    assert((rleaf.pos.castling & cur_req) == cur_req && !rleaf.pos.has_legal_en_passant());
                    max_hm = max(max_hm, rleaf.max_hm);
                    max_rep = max(max_rep, rleaf.max_rep);

                    vector<string> full_r = tr.root_mvs;
                    full_r.insert(full_r.end(), path.begin(), path.end());
                    auto rroot2 = replay_full_fide(tr.root_st, full_r);
                    assert(rroot2.caps == 2 && rroot2.pos.board_fen() == b.board_fen() && rroot2.pos.turn == b.turn);
                    assert((rroot2.pos.castling & cur_req) == cur_req && !rroot2.pos.has_legal_en_passant());
                    max_hm = max(max_hm, rroot2.max_hm);
                    max_rep = max(max_rep, rroot2.max_rep);

                    leaf_games += 2;
                    by_kind[lr.kind]++;
                    return;
                }
                assert(!b.is_checkmate() && !b.is_stalemate());
                for (Move m : b.legal_moves()) {
                    if (b.is_capture(m)) continue;
                    Position nb = b.make_move_unchecked(m);
                    auto npath = path;
                    npath.push_back(m.to_uci());
                    if (b.is_castling(m)) {
                        oo_nodes++;
                        walk(nb, npath, depth + 1, nb.castling & cur_req);
                    } else if ((nb.castling & cur_req) == cur_req) {
                        walk(nb, npath, depth + 1, cur_req);
                    }
                }
            };

        walk(tar, {}, 0, req);
        assert(used.size() == tr.leaves.size());
        covered.insert(tr.fk);
    }

    assert(covered.size() == 448);
    assert(d0_games == 726 && leaf_games == 14410 && fc2_count == 334);
    assert(by_kind["D1"] == 949 && by_kind["D2"] == 6200 && by_kind["D3"] == 56);
    cout << "  PASS 1A: 448/448 closed, 15,136 full FIDE games replayed in clean_chess.hpp! "
         << "max_hm=" << max_hm << ", max_rep=" << max_rep
         << ", FC2=" << fc2_count << ", oo_walked=" << oo_nodes << ", ep_leaves=" << ep_leaves << "\n";
}

// ============================================================================
// 1B: Part 2 — ALL 48 x 2 = 96 qxp_extra_games.txt FIDE games
// ============================================================================
static void audit_part2_extra_seeds() {
    cout << "=== 1B: Clean-room Part 2 (96 qxp extra-seed FIDE games) ===\n";
    ifstream fs(T30 + "qxp_extra_seeds.txt"), fg(T30 + "qxp_extra_games.txt");
    assert(fs && fg);
    string sl, gl;
    int n = 0;
    uint16_t max_hm = 0;
    while (getline(fs, sl)) {
        assert(getline(fg, gl));
        auto p = split_pipe(gl);
        assert(p.size() == 3 && p[0] == sl);
        auto hdr = split_ws(sl);
        string tag = hdr[0];
        int d = stoi(hdr[1]), s = stoi(hdr[2]), r = stoi(hdr[3]);
        uint64_t bu = stoull(hdr[4]), bv = stoull(hdr[5]);
        int end_t = stoi(hdr[6]);
        int tu = tag[1] - '0', tl = tag[2] - '0';
        uint8_t req = req_cr(tu, tl);
        string ref_bfen;
        for (int st = 0; st < 2; st++) {
            Color starter = (st == 0) ? WHITE : BLACK;
            auto rr = replay_full_fide(starter, split_ws(p[1 + st]));
            assert(rr.caps == 2);
            assert(rr.pos.turn == (end_t ? WHITE : BLACK));
            assert((rr.pos.castling & req) == req);
            assert(!rr.pos.has_legal_en_passant() && !rr.pos.in_check());
            assert(rr.pos.pieces(BLACK, KNIGHT) == bu);
            assert(rr.pos.pieces(WHITE, KNIGHT) == bv);
            // Verify exact r encoding on board!
            int r0 = r % 625, fu = (r / 625) & 1, fl = (r / 1250) & 1, kd1 = r / 2500;
            assert(kd1 == (rr.pos.king_square(WHITE) == D1 ? 1 : 0));
            assert(rr.pos.king_square(BLACK) == E8);
            for (int j = 0; j < 4; j++) {
                int v = (r0 / MULT[j]) % 5;
                int rq = rook_sq(j, v);
                assert(rr.pos.piece_type_at(rq) == ROOK && rr.pos.color_at(rq) == (j >= 2 ? WHITE : BLACK));
                if ((HOME[j] ^ 8) != s) {
                    int psq = (v >= 2) ? (HOME[j] ^ 16) : (HOME[j] ^ 8);
                    assert(rr.pos.piece_type_at(psq) == PAWN && rr.pos.color_at(psq) == (j >= 2 ? WHITE : BLACK));
                }
            }
            if (fu) assert(rr.pos.piece_type_at(F6) == PAWN && rr.pos.color_at(F6) == BLACK);
            if (fl) assert(rr.pos.piece_type_at(F3) == PAWN && rr.pos.color_at(F3) == WHITE);
            assert(rr.pos.piece_type_at(d) == PAWN && rr.pos.color_at(d) == (d < 32 ? WHITE : BLACK));
            int org = (abs(d - s) > 10) ? (s + (d < 32 ? 8 : -8)) : s;
            assert(!rr.pos.has_piece(org));
            if (st == 0) ref_bfen = rr.pos.board_fen();
            else assert(rr.pos.board_fen() == ref_bfen);
            max_hm = max(max_hm, rr.max_hm);
        }
        n++;
    }
    assert(n == 48);
    cout << "  PASS 1B: ALL 48 x 2 = 96 qxp extra-seed full FIDE games verified! max_hm=" << max_hm << "\n";
}

// ============================================================================
// Helpers for Part 3 (build_locked_board & clean-room s5/plus.cpp:56 validator)
// ============================================================================
struct LockedState {
    Position pos;
    int mode, tu, tl, X, Y, dp, S_push, A, T, C, z, r;
    string tag, why;
};

static LockedState build_locked_pos(const vector<string>& toks) {
    LockedState ls;
    string ms = toks[0];
    ls.tag = toks[1];
    bool is_q = (ls.tag[0] == 'Q');
    ls.tu = ls.tag[1] - '0';
    ls.tl = ls.tag[2] - '0';
    ls.X = stoi(toks[2]); ls.Y = stoi(toks[3]); ls.dp = stoi(toks[4]);
    ls.A = (ls.Y < 32) ? 1 : 0;
    ls.T = (ls.dp < 32) ? 1 : 0;
    ls.S_push = (ls.T ? 8 : 48) + ls.dp % 8;
    uint64_t u_bb = 0, l_bb = 0;
    if (ms == "3K") {
        ls.mode = 0; ls.C = -1; ls.z = -1;
        ls.r = stoi(toks[5]); u_bb = stoull(toks[6]); l_bb = stoull(toks[7]);
        ls.why = toks[8];
    } else {
        ls.mode = ms[2] - '0';
        ls.C = stoi(toks[5]); ls.z = stoi(toks[6]); ls.r = stoi(toks[7]);
        int x = stoi(toks[8]), y = stoi(toks[9]);
        ls.why = toks[10];
        int first = ls.A, second = 1 - ls.z;
        (ls.z ? l_bb : u_bb) |= bb_sq(ls.C);
        (first ? l_bb : u_bb) |= bb_sq(x);
        (second ? l_bb : u_bb) |= bb_sq(y);
    }
    int r0 = ls.r % 625, fu = (ls.r / 625) & 1, fl = (ls.r / 1250) & 1, kd1 = ls.r / 2500;
    int dv[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
    int x_wing = -1, s_wing = -1;
    for (int j = 0; j < 4; j++) {
        if ((HOME[j] ^ 8) == ls.X) x_wing = j;
        if ((HOME[j] ^ 8) == ls.S_push) s_wing = j;
    }

    Position b = Position::empty();
    b.put_piece(is_q ? (4 - kd1) : 4, WHITE, KING);
    b.put_piece(E8, BLACK, KING);
    b.put_piece(C1, WHITE, BISHOP);
    b.put_piece(C8, BLACK, BISHOP);
    b.put_piece(D8, BLACK, QUEEN);
    b.put_piece(F8, BLACK, BISHOP);
    if (is_q) b.put_piece(F1, WHITE, BISHOP);
    else b.put_piece(D1, WHITE, QUEEN);

    for (int f = 0; f < 8; f++) {
        b.put_piece(8 + f, WHITE, PAWN);
        b.put_piece(48 + f, BLACK, PAWN);
    }
    b.remove_piece(ls.X); b.put_piece(ls.Y, ls.A ? WHITE : BLACK, PAWN);
    b.remove_piece(ls.S_push); b.put_piece(ls.dp, ls.T ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        bool is_xw = (ls.mode <= 1 && j == x_wing);
        bool is_sw = (j == s_wing);
        if (!is_xw && !is_sw && dv[j] >= 2) {
            b.remove_piece(HOME[j] ^ 8);
            b.put_piece(HOME[j] ^ 16, j >= 2 ? WHITE : BLACK, PAWN);
        }
    }
    if (fu) { b.remove_piece(F7); b.put_piece(F6, BLACK, PAWN); }
    if (fl) { b.remove_piece(F2); b.put_piece(F3, WHITE, PAWN); }
    for (int j = 0; j < 4; j++) {
        int rq = rook_sq(j, dv[j]);
        assert(!b.has_piece(rq));
        b.put_piece(rq, j >= 2 ? WHITE : BLACK, ROOK);
    }
    for (int sq = 0; sq < 64; sq++) {
        if ((u_bb >> sq) & 1) { assert(!b.has_piece(sq)); b.put_piece(sq, BLACK, KNIGHT); }
        if ((l_bb >> sq) & 1) { assert(!b.has_piece(sq)); b.put_piece(sq, WHITE, KNIGHT); }
    }
    b.castling = req_cr(ls.tu, ls.tl);
    b.turn = (1 - ls.T) ? WHITE : BLACK;
    assert(b.piece_count() == 30 && b.is_valid());
    ls.pos = b;
    return ls;
}

struct S5Key {
    int r; uint64_t u, v;
    bool operator==(const S5Key& o) const { return r == o.r && u == o.u && v == o.v; }
};
struct S5Hash {
    size_t operator()(const S5Key& k) const {
        uint64_t h = (uint64_t)k.r * 0x9e3779b97f4a7c15ULL;
        h ^= k.u * 0xbf58476d1ce4e5b9ULL;
        h ^= k.v * 0x94d049bb133111ebULL;
        return (size_t)(h ^ (h >> 30));
    }
};
static map<pair<string, int>, unordered_set<S5Key, S5Hash>> S5_BAD;

static void load_s5_bad() {
    ifstream in(T30 + "s5_bad_table.txt");
    assert(in);
    int n; in >> n; assert(n == 61038);
    for (int i = 0; i < n; i++) {
        string tag; int d, r; uint64_t u, v;
        in >> tag >> d >> r >> u >> v;
        S5_BAD[{tag, d}].insert({r, u, v});
    }
}

// STRICT clean-room s5/plus.cpp:32-34, 52-59, 112-113, 267-279 domain validator!
static bool check_s5_pos_strict(const Position& b31, const string& tag, int dp) {
    bool is_q = (tag[0] == 'Q');
    int tu = tag[1] - '0', tl = tag[2] - '0';
    if (dp < 16 || dp >= 48) return false;
    if (is_opening_step(tu, tl, dp)) return false;
    if (!b31.is_valid() || b31.in_check() || b31.piece_count() != 31) return false;
    if (b31.has_legal_en_passant()) return false;
    int T = (dp < 32) ? 1 : 0;
    int S = (T ? 8 : 48) + dp % 8;
    // Turn in s5 is ALWAYS 1 - T (immediately after D pushed by T)!
    if (b31.turn != ((1 - T) ? WHITE : BLACK)) return false;
    // Castling rights must match req_cr(tu, tl)!
    if (b31.castling != req_cr(tu, tl)) return false;
    if (b31.king_square(BLACK) != E8) return false;
    int wk = b31.king_square(WHITE), kd1 = 0;
    if (wk == E1) kd1 = 0;
    else if (wk == D1 && is_q && tl == 0) kd1 = 1;
    else return false;

    if (b31.mailbox[C1] != int(BISHOP) || b31.mailbox[C8] != -int(BISHOP) ||
        b31.mailbox[D8] != -int(QUEEN) || b31.mailbox[F8] != -int(BISHOP)) return false;
    if (is_q ? (b31.mailbox[F1] != int(BISHOP)) : (b31.mailbox[D1] != int(QUEEN))) return false;
    if (b31.piece_type_at(dp) != PAWN || b31.color_at(dp) != (T ? WHITE : BLACK)) return false;

    uint64_t exp_wp = BB_RANK_2, exp_bp = BB_RANK_7;
    if (T) { exp_wp ^= bb_sq(S); exp_wp |= bb_sq(dp); }
    else { exp_bp ^= bb_sq(S); exp_bp |= bb_sq(dp); }

    int dv[4] = {};
    for (int j = 0; j < 4; j++) {
        int h = HOME[j], ph = h ^ 8, ps = h ^ 16;
        Color col = (j >= 2) ? WHITE : BLACK;
        int pcode = col == WHITE ? int(PAWN) : -int(PAWN);
        int rcode = col == WHITE ? int(ROOK) : -int(ROOK);
        bool stepped;
        if (ph == S) {
            stepped = true; // SA-24 s5/plus.cpp:56 rule: edge-D wing MUST have digit >= 2!
        } else {
            stepped = (ps != dp && b31.mailbox[ps] == pcode);
            if (stepped) {
                uint64_t& ep = (j >= 2) ? exp_wp : exp_bp;
                ep ^= bb_sq(ph); ep |= bb_sq(ps);
            }
        }
        if (b31.mailbox[h] == rcode) dv[j] = stepped ? 2 : 0;
        else if (b31.mailbox[h ^ 1] == rcode) dv[j] = stepped ? 3 : 1;
        else if (b31.mailbox[h ^ 8] == rcode && stepped) dv[j] = 4;
        else return false;
    }
    if (tu == 1 && dv[0] != 0 && dv[0] != 2) return false;
    if (tu == 2 && dv[1] != 0 && dv[1] != 2) return false;
    if (tl == 1 && dv[2] != 0 && dv[2] != 2) return false;
    if (tl == 2 && dv[3] != 0 && dv[3] != 2) return false;

    int fu = (tu != 0 && S != F7 && b31.mailbox[F6] == -int(PAWN)) ? 1 : 0;
    int fl = (tl != 0 && S != F2 && b31.mailbox[F3] == int(PAWN)) ? 1 : 0;
    if (fu) { exp_bp ^= bb_sq(F7); exp_bp |= bb_sq(F6); }
    if (fl) { exp_wp ^= bb_sq(F2); exp_wp |= bb_sq(F3); }
    if (b31.pieces(WHITE, PAWN) != exp_wp || b31.pieces(BLACK, PAWN) != exp_bp) return false;

    uint64_t bu = b31.pieces(BLACK, KNIGHT), bv = b31.pieces(WHITE, KNIGHT);
    if (popcount(bu) != 2 || popcount(bv) != 2) return false;
    if ((bu | bv) & req_sq_mask(tu, tl, dp)) return false;

    int r = dv[0] + 5 * dv[1] + 25 * dv[2] + 125 * dv[3] + 625 * fu + 1250 * fl + 2500 * kd1;
    auto it = S5_BAD.find({tag, dp});
    if (it != S5_BAD.end() && it->second.count({r, bu, bv})) return false;
    return true;
}

static bool run_seq_clean(const Position& start, const vector<string>& ucis, const Position& target) {
    Position q = start;
    for (const string& u : ucis) {
        Move m = Move::from_uci(u);
        if (!q.is_legal(m)) return false;
        q = q.make_move_unchecked(m);
    }
    return q.state_key() == target.state_key();
}

// ============================================================================
// 1C, 1D, 1E: Smothered 940 + Final 1,056 Certs + Last 20 (40 Games) + O-O Audit
// ============================================================================
static void audit_part3_certs() {
    cout << "=== 1D: Clean-room 940 smothered mates ===\n";
    {
        ifstream in(T30 + "locked_smothered_audit.txt");
        assert(in);
        string ln;
        int n = 0;
        while (getline(in, ln)) if (!ln.empty()) {
            auto toks = split_ws(ln);
            int sq = stoi(toks[toks.size() - 2]), dsq = stoi(toks[toks.size() - 1]);
            vector<string> btoks(toks.begin(), toks.end() - 1);
            auto ls = build_locked_pos(btoks);
            Move mv(sq, dsq);
            assert(ls.pos.is_legal(mv) && !ls.pos.is_capture(mv));
            Position p = ls.pos.make_move_unchecked(mv);
            assert(p.is_checkmate() && req_cr(ls.tu, ls.tl) != CR_NONE);
            n++;
        }
        assert(n == 940);
        cout << "  PASS 1D: ALL 940/940 smothered mates verified in clean_chess.hpp!\n";
    }

    cout << "=== 1C & 1E: Clean-room 1,066 locked_residuals_open.err + 9,296 s5 certs + 40 FIDE games ===\n";
    load_s5_bad();
    vector<string> open_lines;
    {
        ifstream in(T30 + "locked_residuals_open.err");
        assert(in);
        string ln;
        while (getline(in, ln)) if (!ln.empty()) open_lines.push_back(ln);
    }
    assert(open_lines.size() == 1066);

    struct CertItem { string wkind; int wd; string s5fen; vector<string> seq; };
    map<int, map<string, CertItem>> cert_map;
    int cert_lines = 0;
    {
        ifstream in(T30 + "locked_final_1056.cert");
        assert(in);
        string ln;
        while (getline(in, ln)) if (!ln.empty()) {
            auto p = split_pipe(ln);
            assert(p.size() == 6);
            int idx = stoi(p[0]);
            assert(open_lines[idx] == p[1]);
            auto wk = split_ws(p[3]);
            cert_map[idx][p[2]] = {wk[0], stoi(wk[1]), p[4], split_ws(p[5])};
            cert_lines++;
        }
    }
    assert(cert_lines == 9296);

    map<int, map<string, map<int, vector<string>>>> games_map;
    int glines = 0;
    {
        ifstream in(T30 + "locked_last20_games.txt");
        assert(in);
        string ln;
        while (getline(in, ln)) if (!ln.empty()) {
            auto p = split_pipe(ln);
            assert(p.size() == 5);
            int idx = stoi(p[0]);
            assert(open_lines[idx] == p[1]);
            games_map[idx][p[2]][stoi(p[3])] = split_ws(p[4]);
            glines++;
        }
    }
    assert(glines == 40);

    int ver_s5 = 0, ver_d2_dir = 0, ver_40 = 0;
    int skipped_oo = 0, s5_wrong_turn = 0, s5_bad_domain = 0;
    uint16_t max_hm40 = 0;

    for (int idx = 0; idx < (int)open_lines.size(); idx++) {
        auto ls = build_locked_pos(split_ws(open_lines[idx]));
        uint8_t req = req_cr(ls.tu, ls.tl);
        for (Move m : ls.pos.legal_moves()) {
            if (ls.pos.is_capture(m)) continue;
            if (ls.pos.is_castling(m)) {
                skipped_oo++;
                continue;
            }
            Position p = ls.pos.make_move_unchecked(m);
            if ((p.castling & req) != req) continue;
            if (p.in_check()) {
                if (p.is_checkmate()) { assert(req != CR_NONE); continue; }
                for (Move esc : p.legal_moves()) {
                    if (p.is_capture(esc)) continue;
                    Position p2 = p.make_move_unchecked(esc);
                    if ((p2.castling & req) != req) continue;
                    if (p.piece_type_at(esc.from) == KING &&
                        ((esc.from == E1 && esc.to == D1) || (esc.from == D1 && esc.to == E1)) &&
                        ls.tag[0] == 'Q' && ls.tl == 0) continue;
                    string mv_tag = m.to_uci() + "+" + esc.to_uci();
                    assert(cert_map[idx].count(mv_tag));
                    const auto& ci = cert_map[idx][mv_tag];
                    Position s5b = Position::from_fen(ci.s5fen);
                    if (!check_s5_pos_strict(s5b, ls.tag, ci.wd)) {
                        s5_bad_domain++;
                        cerr << "BAD S5 CHK DOMAIN idx=" << idx << " " << mv_tag << " fen=" << ci.s5fen << "\n";
                    }
                    assert(run_seq_clean(s5b, ci.seq, p2));
                    ver_s5++;
                }
                continue;
            }
            if (ls.pos.piece_type_at(m.from) == PAWN) {
                if (ls.A == (1 - ls.T) && m.from == ls.Y) continue;
                if ((m.from == A2 || m.from == F2 || m.from == H2 || m.from == A7 || m.from == F7 || m.from == H7) &&
                    is_opening_step(ls.tu, ls.tl, m.to)) continue;
                // Check direct 2-ply s5
                if (ls.A != ls.T && !ls.pos.has_piece(ls.X)) {
                    int t_side = ls.T ? ls.tl : ls.tu;
                    bool is_split = (abs(ls.dp - ls.S_push) == 16) &&
                                    (ls.S_push % 8 == 0 || ls.S_push % 8 == 7 || (ls.S_push % 8 == 5 && t_side != 0));
                    int d1_orig = is_split ? (ls.S_push + ls.dp) / 2 : ls.S_push;
                    if (!p.has_piece(d1_orig)) {
                        Position s5b = p;
                        s5b.ep_square = NO_SQ;
                        s5b.remove_piece(ls.dp); s5b.put_piece(d1_orig, ls.T ? WHITE : BLACK, PAWN);
                        s5b.remove_piece(ls.Y); s5b.put_piece(ls.X, ls.A ? WHITE : BLACK, PAWN);
                        s5b.put_piece(ls.Y, (1 - ls.A) ? WHITE : BLACK, KNIGHT);
                        s5b.turn = ls.T ? WHITE : BLACK;
                        if (check_s5_pos_strict(s5b, ls.tag, m.to) &&
                            run_seq_clean(s5b, {Move(d1_orig, ls.dp).to_uci(), Move(ls.X, ls.Y).to_uci()}, p)) {
                            ver_d2_dir++;
                            continue;
                        }
                    }
                }
                string mu = m.to_uci();
                if (cert_map[idx].count(mu)) {
                    const auto& ci = cert_map[idx][mu];
                    Position s5b = Position::from_fen(ci.s5fen);
                    if (!check_s5_pos_strict(s5b, ls.tag, ci.wd)) {
                        s5_bad_domain++;
                        cerr << "BAD S5 D2 DOMAIN idx=" << idx << " " << mu << " fen=" << ci.s5fen << "\n";
                    }
                    assert(run_seq_clean(s5b, ci.seq, p));
                    ver_s5++;
                } else if (games_map[idx].count(mu)) {
                    for (int st = 0; st < 2; st++) {
                        assert(games_map[idx][mu].count(st));
                        Color starter = (st == 1) ? WHITE : BLACK;
                        auto rr = replay_full_fide(starter, games_map[idx][mu][st]);
                        assert(rr.caps == 2 && rr.pos.board_fen() == p.board_fen() && rr.pos.turn == p.turn);
                        assert((rr.pos.castling & req) == req && !rr.pos.has_legal_en_passant());
                        max_hm40 = max(max_hm40, rr.max_hm);
                        ver_40++;
                    }
                } else {
                    throw runtime_error("Uncovered pawn move " + mu + " at idx=" + to_string(idx));
                }
            }
        }
    }
    assert(ver_s5 == 9296 && ver_d2_dir == 3820 && ver_40 == 40 && s5_bad_domain == 0);
    cout << "  PASS 1C/1E (non-O-O): 9,296/9,296 s5 witnesses (0 domain bugs) + 3,820 direct 2-ply s5 + 40/40 FIDE games (max_hm="
         << max_hm40 << ") verified!\n";
    cout << "  *** RED-TEAM FINDING in 1E: " << skipped_oo << " LEGAL post-D O-O moves in locked_residuals_open.err were SKIPPED without closure! ***\n";
}

int main() {
    auto t0 = chrono::steady_clock::now();
    audit_part1();
    audit_part2_extra_seeds();
    audit_part3_certs();
    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "DONE Audit 1 in " << fixed << setprecision(2) << dt << "s.\n";
    return 0;
}
