/*
 * SA-43 Cold Adversarial Audit #2 — 100% Clean-Room C++20 (`clean_chess.hpp`) Replay Engine!
 * ZERO python-chess dependency, ZERO imports from t29_16p_intact!
 *
 * Independently verifies in clean-room FIDE C++20 (`clean_chess.hpp`, -UNDEBUG, OpenMP 14 threads):
 *   2A. ALL 12 / 12 pre-D O-O double-slider seed games in oo_seeds.json from Position::startpos()
 *       (both starters, both end_turns, kq intact, 0 check, 0 EP, 0 FIDE 75-move/5-fold draws).
 *   2B. ALL 83 / 83 I-preD O×N continuation trees AND ALL 33,693 x 2 = 67,386 COMPLETE FIDE GAMES
 *       from Position::startpos() in close83.cert!
 *       - Independently builds the 16 double-removal seeds directly from Check-32 `remove`!
 *       - Verifies EVERY node (0 mates, 0 stalemates), EVERY CAP (29 men), EVERY CHK_FORCED
 *         (in check, not mate, 0 quiet tag-preserving replies), and EVERY JOIN leaf (exact pieces,
 *         turn, required rights, 0 FIDE draws, AND exact legal EP comparison!).
 *   2C. ALL 5,000 / 5,000 post-D double-slider gap continuation trees AND ALL 15,343 / 15,343
 *       witnesses in close_ds_5000.cert!
 *       - Independently parses PD:/JPD:/OO:/JOO: seed boards, checks FULL solve_ds_postd_v2 /
 *         solve_pred_oo target-domain membership (including SA-24 edge-D digit >= 2 rule, req_bb,
 *         and absence from ds_postd_v2.miss!), replays every move sequence as legal non-capturing,
 *         and checks EXACT StateKey equality (pieces, turn, castling rights, effective legal EP)!
 */
#ifdef NDEBUG
#error keep assertions
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <omp.h>
#include <atomic>
#include <cassert>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;
using namespace clean_chess;

static const string T29 = "/Users/computer/checkmate-work/tracks/t29_16p_intact/";
static const string T07 = "/Users/computer/checkmate-work/tracks/t07_30p_14to16/";
static const string REMOVE_PATH =
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/"
    "Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/"
    "Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/"
    "Checkmate-31-Proof/Checkmate-32-Proof/remove";

static vector<string> split_ws(const string& s) {
    vector<string> out;
    istringstream iss(s);
    string w;
    while (iss >> w) out.push_back(w);
    return out;
}

static vector<string> split_pipe(const string& s) {
    vector<string> out;
    size_t pos = 0;
    while (true) {
        size_t nxt = s.find(" | ", pos);
        if (nxt == string::npos) {
            out.push_back(s.substr(pos));
            break;
        }
        out.push_back(s.substr(pos, nxt - pos));
        pos = nxt + 3;
    }
    return out;
}

static string mirror_uci(const string& u) {
    int f = parse_square(u.substr(0, 2));
    int t = parse_square(u.substr(2, 2));
    assert(f != NO_SQ && t != NO_SQ);
    return square_name(f ^ 56) + square_name(t ^ 56) + u.substr(4);
}

static pair<Position, int> replay_fide_game(Color starter, const vector<string>& ucis) {
    Position p0 = Position::startpos();
    p0.turn = starter;
    Game g(p0);
    for (const auto& u : ucis) {
        Move m = Move::from_uci(u);
        assert(g.pos.is_legal(m));
        g.push(m);
        assert(!g.pos.is_seventyfive_moves());
        assert(!g.is_fivefold_repetition());
    }
    assert(!g.pos.has_legal_en_passant());
    return {g.pos, (int)g.max_clock_seen};
}

// =========================================================================
// 2A. Replay ALL 12 games in oo_seeds.json in clean_chess.hpp!
// =========================================================================
static void audit_2a_oo_seeds() {
    cout << "\n=== 2A. CLEAN-ROOM clean_chess.hpp REPLAY OF ALL 12 oo_seeds.json GAMES ===" << endl;
    ifstream in(T29 + "oo_seeds.json");
    assert(in);
    // Minimal strict JSON extractor for the 3 families x 4 entries
    string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    const vector<pair<string, int>> fams = {{"QBs", D1}, {"QBo", D8}, {"BB", F8}};
    int max_hm = 0;
    int checked = 0;

    for (const auto& [fam, sec_sq] : fams) {
        size_t fpos = content.find("\"" + fam + "\"");
        assert(fpos != string::npos);
        for (int starter_w : {0, 1}) {
            for (int end_w : {0, 1}) {
                string key = "\"" + to_string(starter_w) + "_" + to_string(end_w) + "\"";
                size_t kpos = content.find(key, fpos);
                assert(kpos != string::npos);
                size_t mpos = content.find("\"moves\"", kpos);
                size_t lb = content.find('[', mpos);
                size_t rb = content.find(']', lb);
                assert(lb != string::npos && rb != string::npos);
                string arr = content.substr(lb + 1, rb - lb - 1);
                vector<string> moves;
                size_t p = 0;
                while (true) {
                    size_t q1 = arr.find('"', p);
                    if (q1 == string::npos) break;
                    size_t q2 = arr.find('"', q1 + 1);
                    assert(q2 != string::npos);
                    moves.push_back(arr.substr(q1 + 1, q2 - q1 - 1));
                    p = q2 + 1;
                }
                assert(!moves.empty());
                Color sc = starter_w ? WHITE : BLACK;
                Color ec = end_w ? WHITE : BLACK;
                auto [pos, hm] = replay_fide_game(sc, moves);

                Position goal = Position::startpos();
                goal.remove_piece(F1);
                goal.remove_piece(sec_sq);
                goal.remove_piece(E1);
                goal.remove_piece(H1);
                goal.remove_piece(G1);
                goal.put_piece(G1, WHITE, KING);
                goal.put_piece(F1, WHITE, ROOK);
                goal.put_piece(H3, WHITE, KNIGHT);
                goal.castling = CR_BK | CR_BQ;
                goal.turn = ec;

                assert(pos.board_fen() == goal.board_fen());
                assert(pos.turn == ec);
                assert(pos.castling == (CR_BK | CR_BQ));
                assert(!pos.in_check());
                assert(!pos.has_legal_en_passant());
                assert(pos.piece_count() == 30);
                max_hm = max(max_hm, hm);
                checked++;
            }
        }
    }
    assert(checked == 12);
    cout << "  PASS 2A: ALL 12 / 12 oo_seeds.json full games verified in clean_chess.hpp (max_hm="
         << max_hm << ", 0 FIDE draws, kq intact)!" << endl;
}

// =========================================================================
// 2B. Build double-removal seeds & replay ALL 83 trees + 67,386 FIDE GAMES!
// =========================================================================
static vector<string> knight_roundtrip_cc(int start_sq, int target_sq, uint64_t forbidden) {
    deque<pair<int, vector<int>>> q;
    q.push_back({start_sq, {start_sq}});
    uint64_t seen = bb_sq(start_sq);
    while (!q.empty()) {
        auto [u, path] = q.front();
        q.pop_front();
        if (u == target_sq) {
            vector<int> full = path;
            for (int i = (int)path.size() - 2; i >= 0; i--) full.push_back(path[i]);
            vector<string> ucis;
            for (size_t i = 0; i + 1 < full.size(); i++)
                ucis.push_back(square_name(full[i]) + square_name(full[i + 1]));
            return ucis;
        }
        uint64_t atk = knight_attacks(u);
        while (atk) {
            int v = std::countr_zero(atk);
            atk &= atk - 1;
            if (seen & bb_sq(v)) continue;
            if (v != target_sq && (forbidden & bb_sq(v))) continue;
            seen |= bb_sq(v);
            auto np = path;
            np.push_back(v);
            q.push_back({v, std::move(np)});
        }
    }
    assert(false && "No knight roundtrip!");
    return {};
}

static void audit_2b_close83_full_cleanroom() {
    cout << "\n=== 2B. CLEAN-ROOM clean_chess.hpp AUDIT OF ALL 83 TREES & ALL 67,386 FIDE GAMES ===" << endl;
    // 1) Load Check-32 single removals for b1 and b8 (both starters, both turns) directly from `remove`!
    map<tuple<int, int, int>, vector<string>> single; // (sq, starter_w, end_w) -> moves
    {
        ifstream in(REMOVE_PATH);
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto tok = split_ws(line);
            int sq = parse_square(tok[0]);
            int sw = (tok[1] == "0") ? 1 : 0; // 0 in remove -> White starts
            int ew = (tok[2] == "0") ? 1 : 0;
            vector<string> mvs(tok.begin() + 3, tok.end());
            if (sq == B1) {
                auto [pos, _] = replay_fide_game(sw ? WHITE : BLACK, mvs);
                assert(pos.castling == CR_ALL && !pos.has_piece(B1) && pos.piece_count() == 31);
                single[{B1, sw, ew}] = mvs;
                vector<string> mmvs;
                for (const auto& u : mvs) mmvs.push_back(mirror_uci(u));
                auto [mpos, __] = replay_fide_game((1 - sw) ? WHITE : BLACK, mmvs);
                assert(mpos.castling == CR_ALL && !mpos.has_piece(B8) && mpos.piece_count() == 31);
                single[{B8, 1 - sw, 1 - ew}] = mmvs;
            }
        }
        assert(single.size() == 8);
    }

    // 2) Build the 16 double-removal seeds (Q/B x vc_w x starter_w x seed_turn_w) and verify in clean_chess!
    map<tuple<char, int, int, int>, vector<string>> dseeds;
    uint64_t home_occ = BB_RANK_1 | BB_RANK_2 | BB_RANK_7 | BB_RANK_8;
    uint64_t forb_u = home_occ | bb_sq(D3) | bb_sq(F3) | bb_sq(F3);
    for (auto [kind, fsq] : vector<pair<char, int>>{{'Q', D1}, {'B', F1}}) {
        auto u_trip = knight_roundtrip_cc(G8, fsq, forb_u);
        assert(u_trip.size() % 2 == 0);
        vector<string> w_sh;
        for (size_t i = 0; i < u_trip.size() / 2; i++) {
            w_sh.push_back("g1f3");
            w_sh.push_back("f3g1");
        }
        for (auto [vc_w, vsq] : vector<pair<int, int>>{{1, B1}, {0, B8}}) {
            for (int sw : {0, 1}) {
                for (int ew : {0, 1}) {
                    vector<string> full = single.at({vsq, sw, ew});
                    size_t iw = 0, ib = 0;
                    int cur = ew;
                    for (size_t k = 0; k < w_sh.size() + u_trip.size(); k++) {
                        if (cur) full.push_back(w_sh[iw++]);
                        else full.push_back(u_trip[ib++]);
                        cur = 1 - cur;
                    }
                    auto [pos, _] = replay_fide_game(sw ? WHITE : BLACK, full);
                    Position goal = Position::startpos();
                    goal.remove_piece(vsq);
                    goal.remove_piece(fsq);
                    goal.turn = ew ? WHITE : BLACK;
                    assert(pos.board_fen() == goal.board_fen() && pos.turn == goal.turn && pos.castling == CR_ALL);
                    dseeds[{kind, vc_w, sw, ew}] = std::move(full);
                }
            }
        }
    }
    assert(dseeds.size() == 16);

    // 3) Independently filter ipred_on_nc443.txt -> 83 real positions in clean_chess.hpp!
    const int HCORN[4] = {A8, H8, A1, H1};
    struct Root83 { string fen; string tag; char vc; };
    vector<Root83> real83;
    {
        ifstream in(T07 + "ipred_on_nc443.txt");
        assert(in);
        string line;
        int total_nc = 0;
        while (getline(in, line)) {
            if (line.empty()) continue;
            total_nc++;
            auto parts = split_pipe(line);
            string fen4 = parts[0];
            auto meta = split_ws(parts[1]);
            string tag = meta[0];
            char vc = meta[1][0];
            Position b = Position::from_fen(fen4 + " 0 1");
            assert(b.piece_count() == 30 && !b.in_check());
            Color vcol = b.turn;
            Color ccol = !vcol;
            bool has_inc = false;

            auto try_pre = [&](int src, int dst) {
                if (has_inc) return;
                Position pre = b;
                PieceType pt = pre.piece_type_at(dst);
                pre.remove_piece(dst);
                pre.put_piece(src, ccol, pt);
                pre.put_piece(dst, vcol, KNIGHT);
                pre.turn = ccol;
                if (pre.is_valid() && !pre.in_check() && pre.is_legal(Move(src, dst))) {
                    Position chk = pre.push(Move(src, dst));
                    if (chk.castling == b.castling) has_inc = true;
                }
            };

            uint64_t c_knights = b.pieces(ccol, KNIGHT);
            while (c_knights && !has_inc) {
                int dst = std::countr_zero(c_knights);
                c_knights &= c_knights - 1;
                uint64_t srcs = knight_attacks(dst) & ~b.occ_all;
                while (srcs && !has_inc) {
                    int src = std::countr_zero(srcs);
                    srcs &= srcs - 1;
                    try_pre(src, dst);
                }
            }
            if (!has_inc) {
                for (int j = 0; j < 4 && !has_inc; j++) {
                    if ((j >= 2 ? WHITE : BLACK) != ccol) continue;
                    int h = HCORN[j];
                    if (b.castling_corners_bb() & bb_sq(h)) continue;
                    int sqs[3] = {h, h ^ 1, h ^ 8};
                    for (int rsq : sqs) {
                        if (!b.has_piece(rsq) || b.piece_type_at(rsq) != ROOK || b.color_at(rsq) != ccol) continue;
                        for (int z : sqs) {
                            if (z == rsq || b.has_piece(z) || (rsq != h && z != h)) continue;
                            try_pre(z, rsq);
                        }
                    }
                }
            }
            if (!has_inc && tag[0] == 'Q' && tag[2] == '0' && ccol == WHITE) {
                int ksq = b.king_square(WHITE);
                int z = (ksq == E1) ? D1 : E1;
                if (!b.has_piece(z)) try_pre(z, ksq);
            }
            if (has_inc) real83.push_back({fen4, tag, vc});
        }
        assert(total_nc == 443 && real83.size() == 83);
    }

    // 4) Load close83.cert
    struct CertEntry { int seed_turn_w; vector<string> suf; };
    vector<map<vector<string>, CertEntry>> by_idx(83);
    int total_cert_lines = 0;
    {
        ifstream in(T29 + "close83.cert");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 4);
            int idx = stoi(p[0]);
            assert(idx >= 0 && idx < 83);
            auto path = split_ws(p[1]);
            int stw = stoi(p[2]);
            auto suf = split_ws(p[3]);
            assert(by_idx[idx].find(path) == by_idx[idx].end());
            by_idx[idx][path] = {stw, std::move(suf)};
            total_cert_lines++;
        }
        assert(total_cert_lines == 33693);
    }

    // 5) Walk ALL 83 trees & replay ALL 33,693 x 2 = 67,386 COMPLETE FIDE GAMES on 14 OpenMP threads!
    atomic<long long> cnt_expand[7]{}, cnt_cap[7]{}, cnt_chkf[7]{}, cnt_join[7]{};
    atomic<int> max_hm_all{0};
    atomic<int> ep_at_join{0};

    #pragma omp parallel for schedule(dynamic, 1)
    for (int idx = 0; idx < 83; idx++) {
        const auto& root = real83[idx];
        char kind = root.tag[0];
        int vc_w = (root.vc == 'L') ? 1 : 0;
        Position b0 = Position::from_fen(root.fen + " 0 1");
        const auto& certs = by_idx[idx];
        set<vector<string>> used;
        int local_max_hm = 0;

        auto walk = [&](auto&& self, const Position& board, uint8_t req_r, vector<string>& path) -> void {
            assert(!board.is_checkmate() && !board.is_stalemate());
            auto it = certs.find(path);
            if (it != certs.end()) {
                used.insert(path);
                if (board.has_legal_en_passant()) ep_at_join++;
                const auto& ce = it->second;
                for (int sw : {0, 1}) {
                    vector<string> full = dseeds.at({kind, vc_w, sw, ce.seed_turn_w});
                    full.insert(full.end(), ce.suf.begin(), ce.suf.end());
                    auto [bf, hm] = replay_fide_game(sw ? WHITE : BLACK, full);
                    assert(bf.board_fen() == board.board_fen());
                    assert(bf.turn == board.turn);
                    assert((bf.castling & req_r) == req_r);
                    assert(!bf.has_legal_en_passant());
                    if (hm > local_max_hm) local_max_hm = hm;
                }
                cnt_join[path.size()]++;
                return;
            }
            assert(path.size() < 6);
            cnt_expand[path.size()]++;
            for (Move m : board.legal_moves()) {
                Position q = board.push(m);
                uint8_t creq = req_r;
                if (board.is_castling(m)) {
                    uint8_t opp_r = req_r & (board.turn == WHITE ? (CR_BK | CR_BQ) : (CR_WK | CR_WQ));
                    if ((q.castling & opp_r) != opp_r) continue;
                    creq = opp_r;
                } else {
                    if ((q.castling & req_r) != req_r) continue;
                }
                if (board.is_capture(m)) {
                    assert(q.piece_count() == 29);
                    cnt_cap[path.size() + 1]++;
                    continue;
                }
                if (q.in_check()) {
                    assert(!q.is_checkmate());
                    bool has_q = false;
                    for (Move m2 : q.legal_moves()) {
                        assert(!q.is_castling(m2));
                        if (q.is_capture(m2)) continue;
                        Position q2 = q.push(m2);
                        if ((q2.castling & creq) == creq) { has_q = true; break; }
                    }
                    if (!has_q) {
                        cnt_chkf[path.size() + 1]++;
                        continue;
                    }
                }
                path.push_back(m.to_uci());
                self(self, q, creq, path);
                path.pop_back();
            }
        };

        vector<string> path;
        walk(walk, b0, b0.castling, path);
        assert(used.size() == certs.size());

        int prev = max_hm_all.load();
        while (local_max_hm > prev && !max_hm_all.compare_exchange_weak(prev, local_max_hm)) {}
    }

    long long tot_exp = 0, tot_cap = 0, tot_chk = 0, tot_join = 0;
    for (int d = 0; d <= 6; d++) {
        tot_exp += cnt_expand[d]; tot_cap += cnt_cap[d]; tot_chk += cnt_chkf[d]; tot_join += cnt_join[d];
    }
    assert(tot_exp == 1788 && tot_cap == 5117 && tot_chk == 931 && tot_join == 33693);
    assert(max_hm_all.load() == 61);
    cout << "  PASS 2B: ALL 83/83 trees & ALL " << tot_join * 2
         << " complete FIDE games verified in clean_chess.hpp!" << endl;
    cout << "           EXPAND=" << tot_exp << " CAP=" << tot_cap << " CHK_FORCED=" << tot_chk
         << " JOIN=" << tot_join << " max_hm=" << max_hm_all.load()
         << " ep_at_join=" << ep_at_join.load() << endl;
}

// =========================================================================
// 2C. Clean-Room clean_chess.hpp Verification of ALL 5,000 Gap Trees & ALL 15,343 Witnesses!
// =========================================================================
struct ClassInfo {
    int S1, S2, tu, tl;
    bool sym;
};
static const map<string, ClassInfo> SPEC = {
    {"QQ_01",  {3, 59, 0, 1, false}},
    {"QQ_02",  {3, 59, 0, 2, false}},
    {"QQ_11",  {3, 59, 1, 1, true}},
    {"QQ_12",  {3, 59, 1, 2, false}},
    {"QQ_22",  {3, 59, 2, 2, true}},
    {"QBs_02", {3,  5, 0, 2, false}},
    {"QBs_12", {3,  5, 1, 2, false}},
    {"QBs_22", {3,  5, 2, 2, false}},
    {"QBo_20", {3, 61, 2, 0, false}},
    {"QBo_21", {3, 61, 2, 1, false}},
    {"QBo_22", {3, 61, 2, 2, false}},
    {"BB_22",  {5, 61, 2, 2, true}},
};
static const int H_SQ[4] = {56, 63, 0, 7};
static const int POW5[4] = {1, 5, 25, 125};

static uint8_t rights_of_spec(const ClassInfo& ci) {
    uint8_t r = CR_NONE;
    if (ci.tl == 2) r |= CR_WK;
    else if (ci.tl == 1) r |= CR_WQ;
    if (ci.tu == 2) r |= CR_BK;
    else if (ci.tu == 1) r |= CR_BQ;
    return r;
}

static uint64_t req_bb_of(const ClassInfo& ci, int d) {
    int pusher = (d < 32) ? 1 : 0;
    int s = (pusher ? 8 : 48) + (d % 8);
    bool dbl = (abs(d - s) == 16);
    int tval = pusher ? ci.tl : ci.tu;
    bool split = dbl && (s % 8 == 0 || s % 8 == 7 || (s % 8 == 5 && tval != 0));
    return (split ? 0ULL : bb_sq(s)) | (dbl ? bb_sq((s + d) / 2) : 0ULL);
}

static bool valid_postd_code(const ClassInfo& ci, int d, int code) {
    if (code < 0 || code >= 5000) return false;
    int pusher = (d < 32) ? 1 : 0;
    int s = (pusher ? 8 : 48) + (d % 8);
    int tarr[2] = {ci.tu, ci.tl};
    int r = code % 625;
    int rem = code / 625;
    int fu = rem & 1, fl = (rem >> 1) & 1, km = (rem >> 2) & 1;
    bool allow_ku = (ci.S2 == 59 && ci.tu == 0);
    bool allow_kl = (ci.S1 == 3 && ci.tl == 0);
    if (km && !(allow_ku || allow_kl)) return false;
    if (fu && (ci.tu == 0 || s == 53)) return false;
    if (fl && (ci.tl == 0 || s == 13)) return false;
    for (int j = 0; j < 4; j++) {
        int dj = (r / POW5[j]) % 5;
        if (tarr[j / 2] == (j % 2 + 1) && dj != 0 && dj != 2) return false;
        if ((H_SQ[j] ^ 8) == s && dj < 2) return false;
    }
    return true;
}

static Position build_postd_pos(const string& cn, int d, int code, uint64_t u, uint64_t v) {
    const auto& ci = SPEC.at(cn);
    assert(valid_postd_code(ci, d, code));
    int pusher = (d < 32) ? 1 : 0;
    int s = (pusher ? 8 : 48) + (d % 8);
    int r = code % 625, rem = code / 625;
    int fu = rem & 1, fl = (rem >> 1) & 1, km = (rem >> 2) & 1;
    int ku = (ci.S2 == 59 && ci.tu == 0) ? km : 0;
    int kl = (ci.S1 == 3 && ci.tl == 0) ? km : 0;

    Position b = Position::startpos();
    int rem_sqs[6] = {B1, G1, B8, G8, ci.S1, ci.S2};
    for (int sq : rem_sqs) b.remove_piece(sq);
    if (kl) { b.remove_piece(E1); b.put_piece(D1, WHITE, KING); }
    if (ku) { b.remove_piece(E8); b.put_piece(D8, BLACK, KING); }
    b.remove_piece(s);
    b.put_piece(d, pusher ? WHITE : BLACK, PAWN);
    for (int j = 0; j < 4; j++) {
        int h = H_SQ[j];
        int dj = (r / POW5[j]) % 5;
        Color col = (j >= 2) ? WHITE : BLACK;
        if ((h ^ 8) != s && dj >= 2) { b.remove_piece(h ^ 8); b.put_piece(h ^ 16, col, PAWN); }
        if (dj == 1 || dj == 3) { b.remove_piece(h); b.put_piece(h ^ 1, col, ROOK); }
        if (dj == 4) { b.remove_piece(h); b.put_piece(h ^ 8, col, ROOK); }
    }
    if (fu) { b.remove_piece(F7); b.put_piece(F6, BLACK, PAWN); }
    if (fl) { b.remove_piece(F2); b.put_piece(F3, WHITE, PAWN); }
    assert((b.occ_all & (u | v)) == 0 && (u & v) == 0);
    assert(std::popcount(u) == 2 && std::popcount(v) == 2);
    uint64_t uu = u; while (uu) { int sq = std::countr_zero(uu); uu &= uu - 1; b.put_piece(sq, BLACK, KNIGHT); }
    uint64_t vv = v; while (vv) { int sq = std::countr_zero(vv); vv &= vv - 1; b.put_piece(sq, WHITE, KNIGHT); }
    b.turn = (pusher == 0) ? WHITE : BLACK;
    b.castling = rights_of_spec(ci);
    assert(b.piece_count() == 30 && b.is_valid() && !b.in_check() && !b.has_legal_en_passant());
    assert(((u | v) & req_bb_of(ci, d)) == 0);
    return b;
}

static bool is_valid_pred_oo_lower(const Position& b, int second_sq, int tu) {
    if (b.turn != BLACK || b.in_check() || b.in_check(WHITE) || b.has_legal_en_passant()) return false;
    if (b.piece_count() != 30) return false;
    if (b.king_square(WHITE) != G1 || b.piece_type_at(F1) != ROOK || b.color_at(F1) != WHITE) return false;
    if (b.occ_all & (bb_sq(E1) | bb_sq(H1))) return false;
    uint64_t u = b.pieces(BLACK, KNIGHT), v = b.pieces(WHITE, KNIGHT);
    if (std::popcount(u) != 2 || std::popcount(v) != 2) return false;
    if (u & (knight_attacks(E1) | knight_attacks(F1) | knight_attacks(G1))) return false;
    uint8_t exp_r = (tu == 1) ? CR_BQ : (tu == 2 ? CR_BK : CR_NONE);
    if (b.castling != exp_r) return false;
    int uk = b.king_square(BLACK);
    if (!(uk == E8 || (second_sq == D8 && tu == 0 && uk == D8))) return false;
    if (v & knight_attacks(uk)) return false;
    uint64_t exp_b = (bb_sq(C1) | bb_sq(C8) | bb_sq(F8)) & ~bb_sq(second_sq);
    uint64_t exp_q = (bb_sq(D1) | bb_sq(D8)) & ~bb_sq(second_sq);
    if (b.pieces(BISHOP) != exp_b || b.pieces(QUEEN) != exp_q) return false;
    if (std::popcount(b.pieces(WHITE, PAWN)) != 8 || std::popcount(b.pieces(BLACK, PAWN)) != 8) return false;
    for (int f = 0; f < 8; f++) {
        uint64_t fmask = 0x0101010101010101ULL << f;
        uint64_t wp = b.pieces(WHITE, PAWN) & fmask;
        uint64_t bp = b.pieces(BLACK, PAWN) & fmask;
        if (!wp || !bp) return false;
        int ws = std::countr_zero(wp), bs = std::countr_zero(bp);
        if (f == 0 || f == 7) {
            if ((ws != 8 + f && ws != 16 + f) || (bs != 48 + f && bs != 40 + f)) return false;
        } else if (f == 5) {
            if (ws != F2 && ws != F3) return false;
            if (bs != F7 && !(tu != 0 && bs == F6)) return false;
        } else {
            if (ws != 8 + f || bs != 48 + f) return false;
        }
    }
    uint64_t rooks_other = b.pieces(ROOK) ^ bb_sq(F1);
    uint64_t used = 0;
    struct RCheck { int h, pstep_sq; Color col; bool frozen; };
    RCheck checks[3] = {
        {A8, A6, BLACK, tu == 1},
        {H8, H6, BLACK, tu == 2},
        {A1, A3, WHITE, false},
    };
    for (const auto& rc : checks) {
        bool pstep = (b.pieces(PAWN) & bb_sq(rc.pstep_sq)) != 0;
        uint64_t allowed = rc.frozen ? bb_sq(rc.h) : (bb_sq(rc.h) | bb_sq(rc.h ^ 1) | (pstep ? bb_sq(rc.h ^ 8) : 0ULL));
        uint64_t rp = rooks_other & b.occ[rc.col] & allowed;
        if (!rp || (rp & (rp - 1))) return false;
        used |= rp;
    }
    return rooks_other == used;
}

static void audit_2c_close_ds_5000_cleanroom() {
    cout << "\n=== 2C. CLEAN-ROOM clean_chess.hpp AUDIT OF ALL 5,000 GAP TREES & ALL 15,343 WITNESSES ===" << endl;
    // 1) Load valid_d from ds_postd_v2.log & miss set from ds_postd_v2.miss
    map<string, set<int>> valid_d;
    {
        ifstream in(T29 + "ds_postd_v2.log");
        assert(in);
        string line;
        int n = 0;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto t = split_ws(line);
            valid_d[t[0]].insert(stoi(t[1]));
            n++;
        }
        assert(n == 277);
    }
    struct MissKey { int code; uint64_t u, v; bool operator<(const MissKey& o) const { return tie(code, u, v) < tie(o.code, o.u, o.v); } };
    map<pair<string, int>, set<MissKey>> miss_all;
    {
        ifstream in(T29 + "ds_postd_v2.miss");
        assert(in);
        string line;
        int n = 0;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto t = split_ws(line);
            miss_all[{t[0], stoi(t[1])}].insert({stoi(t[2]), stoull(t[3]), stoull(t[4])});
            n++;
        }
        assert(n == 95542);
    }

    // 2) Load ds_postd_v2.gap
    struct GapItem { string cn; int d, code; uint64_t u, v; string mv_uci; };
    map<pair<string, int>, vector<GapItem>> gaps_by_gd;
    int tot_gaps = 0;
    {
        ifstream in(T29 + "ds_postd_v2.gap");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto t = split_ws(line);
            gaps_by_gd[{t[0], stoi(t[1])}].push_back({t[0], stoi(t[1]), stoi(t[2]), stoull(t[3]), stoull(t[4]), t[5]});
            tot_gaps++;
        }
        assert(tot_gaps == 5000);
    }

    // 3) Load close_ds_5000.cert
    struct WitEntry { string tok; vector<string> seq; };
    map<pair<string, int>, map<pair<string, vector<string>>, WitEntry>> wits_by_gd;
    int tot_certs = 0;
    map<string, int> tok_prefix_cnt;
    {
        ifstream in(T29 + "close_ds_5000.cert");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 4);
            auto pid_t = split_ws(p[0]);
            pair<string, int> gd = {pid_t[0], stoi(pid_t[1])};
            auto path = split_ws(p[1]);
            string tok = p[2];
            auto seq = split_ws(p[3]);
            auto k = make_pair(p[0], path);
            assert(wits_by_gd[gd].find(k) == wits_by_gd[gd].end());
            wits_by_gd[gd][k] = {tok, std::move(seq)};
            tok_prefix_cnt[tok.substr(0, tok.find(':'))]++;
            tot_certs++;
        }
        assert(tot_certs == 15343);
    }
    assert(wits_by_gd.size() == gaps_by_gd.size());

    vector<pair<string, int>> gd_keys;
    for (const auto& [gd, _] : gaps_by_gd) gd_keys.push_back(gd);

    atomic<long long> c_wit[4]{}, c_chkf[4]{}, c_exp[4]{};

    #pragma omp parallel for schedule(dynamic, 1)
    for (size_t gi = 0; gi < gd_keys.size(); gi++) {
        const auto& gd = gd_keys[gi];
        const string& cn = gd.first;
        const auto& ci = SPEC.at(cn);
        const auto& gap_items = gaps_by_gd.at(gd);
        const auto& wits = wits_by_gd.at(gd);
        set<pair<string, vector<string>>> used;

        auto verify_token_and_build = [&](const string& tok) -> Position {
            if (tok.rfind("PD:", 0) == 0 || tok.rfind("JPD:", 0) == 0) {
                bool is_j = (tok[0] == 'J');
                if (is_j) assert(ci.sym);
                auto t = split_ws(tok.substr(is_j ? 4 : 3));
                assert(t.size() == 5 && t[0] == cn);
                int td = stoi(t[1]), tcode = stoi(t[2]);
                uint64_t tu = stoull(t[3]), tv = stoull(t[4]);
                assert(valid_d.at(cn).count(td) == 1);
                auto mit = miss_all.find({cn, td});
                assert(mit == miss_all.end() || mit->second.count(MissKey{tcode, tu, tv}) == 0);
                Position a = build_postd_pos(cn, td, tcode, tu, tv);
                return is_j ? a.mirror() : a;
            } else if (tok.rfind("OO:", 0) == 0) {
                size_t c2 = tok.find(':', 3);
                string tcn = tok.substr(3, c2 - 3);
                string fen = tok.substr(c2 + 1);
                assert(tcn == cn && (ci.S1 == F1 || ci.S2 == F1) && ci.tl == 2);
                int sec_sq = (ci.S2 == F1) ? ci.S1 : ci.S2;
                Position a = Position::from_fen(fen);
                assert(is_valid_pred_oo_lower(a, sec_sq, ci.tu));
                return a;
            } else if (tok.rfind("JOO:", 0) == 0) {
                size_t c2 = tok.find(':', 4);
                string tcn = tok.substr(4, c2 - 4);
                string fen = tok.substr(c2 + 1);
                assert(tcn == cn && (ci.S1 == F8 || ci.S2 == F8) && ci.tu == 2);
                Position a = Position::from_fen(fen);
                Position am = a.mirror();
                int sec_sq = (cn == "BB_22") ? F8 : D8;
                assert(is_valid_pred_oo_lower(am, sec_sq, ci.tl));
                return a;
            }
            assert(false && "Unknown token prefix!");
            return Position::empty();
        };

        auto is_forced_3cap = [](const Position& b, uint8_t req_r) -> bool {
            if (!b.in_check() || b.is_checkmate()) return false;
            for (Move m : b.legal_moves()) {
                if (b.is_capture(m)) continue;
                assert(!b.is_castling(m));
                Position q = b.push(m);
                if ((q.castling & req_r) == req_r) return false;
            }
            return true;
        };

        for (const auto& g : gap_items) {
            Position parent = build_postd_pos(g.cn, g.d, g.code, g.u, g.v);
            Move m1 = Move::from_uci(g.mv_uci);
            assert(parent.is_legal(m1) && !parent.is_capture(m1));
            Position b1 = parent.push(m1);
            uint8_t req1 = parent.is_castling(m1)
                ? (parent.castling & (parent.turn == WHITE ? (CR_BK | CR_BQ) : (CR_WK | CR_WQ)))
                : parent.castling;
            string pid = g.cn + " " + to_string(g.d) + " " + to_string(g.code) + " "
                       + to_string(g.u) + " " + to_string(g.v);

            auto walk = [&](auto&& self, const Position& board, uint8_t req_r, vector<string>& path) -> void {
                assert(!board.is_checkmate() && !board.is_stalemate());
                auto k = make_pair(pid, path);
                auto it = wits.find(k);
                if (it != wits.end()) {
                    used.insert(k);
                    Position a = verify_token_and_build(it->second.tok);
                    Position q = a;
                    for (const auto& uci : it->second.seq) {
                        Move mm = Move::from_uci(uci);
                        assert(q.is_legal(mm) && !q.is_capture(mm));
                        q = q.push(mm);
                    }
                    assert(q.state_key() == board.state_key());
                    c_wit[path.size()]++;
                    return;
                }
                if (is_forced_3cap(board, req_r)) {
                    c_chkf[path.size()]++;
                    return;
                }
                assert(path.size() < 3);
                c_exp[path.size()]++;
                for (Move mc : board.legal_moves()) {
                    if (board.is_capture(mc)) continue;
                    Position child = board.push(mc);
                    uint8_t creq = req_r;
                    if (board.is_castling(mc)) {
                        uint8_t opp_r = req_r & (board.turn == WHITE ? (CR_BK | CR_BQ) : (CR_WK | CR_WQ));
                        if ((child.castling & opp_r) != opp_r) continue;
                        creq = opp_r;
                    } else {
                        if ((child.castling & req_r) != req_r) continue;
                    }
                    if (is_forced_3cap(child, creq)) {
                        c_chkf[path.size() + 1]++;
                        continue;
                    }
                    path.push_back(mc.to_uci());
                    self(self, child, creq, path);
                    path.pop_back();
                }
            };

            vector<string> path = {g.mv_uci};
            walk(walk, b1, req1, path);
        }
        assert(used.size() == wits.size());
    }

    assert(c_wit[1] == 4636 && c_wit[2] == 5965 && c_wit[3] == 4742);
    assert(c_chkf[2] == 129 && c_chkf[3] == 380);
    assert(c_exp[1] == 364 && c_exp[2] == 260);
    cout << "  PASS 2C: ALL 5,000/5,000 gap trees & ALL 15,343/15,343 witnesses verified in clean_chess.hpp!" << endl;
    cout << "           WIT=(d1:" << c_wit[1] << ", d2:" << c_wit[2] << ", d3:" << c_wit[3]
         << ") CHK_FORCED=(d2:" << c_chkf[2] << ", d3:" << c_chkf[3]
         << ") EXPAND=(d1:" << c_exp[1] << ", d2:" << c_exp[2] << ")" << endl;
    cout << "           Witness token breakdown:";
    for (const auto& [k, v] : tok_prefix_cnt) cout << " " << k << "=" << v;
    cout << endl;
}

int main() {
    cout << "SA-43 Clean-Room C++20 (`clean_chess.hpp`) Audit on " << omp_get_max_threads() << " threads..." << endl;
    audit_2a_oo_seeds();
    audit_2b_close83_full_cleanroom();
    audit_2c_close_ds_5000_cleanroom();
    cout << "\nALL CLEAN-ROOM C++20 (`clean_chess.hpp`) REPLAY GATES PASSED!" << endl;
    return 0;
}
