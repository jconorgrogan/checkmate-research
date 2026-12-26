// Independent Clean-Room Verifier for ALL 25,802 Raw Post-D nb=5 Exits -> 19,227 Unique Targets!
// Independently verifies:
//   1. All 4 raw exit files sum to 25,802 raw exits (6,622 (5,11) + 15,674 (5,12) + 3,506 (5,13)),
//      and 100.000% of raw exits map to one of the 19,227 unique targets in postd_targets_19227.txt.
//   2. certs_postd_nb5.txt closes 19,209 / 19,227 targets at PURE DEPTH 0 (incl. 4,545/4,545 (5,11)
//      and 2,528/2,528 (5,13)), with all 19,209 * 4 = 76,836 startpos proof games replayed and verified
//      (exact board, turn, req_cr, 0 EP, halfmove_clock < 150, piece_count >= 29 at every ply!).
//   3. The exact remaining 18 targets are all (5,12) non-check turn=BLACK targets whose EVERY legal
//      req_cr-preserving quiet exit (473/473) is closed at Depth 0 in certs_postd_oxp35_d1.txt
//      (all 473 * 4 = 1,892 games verified with piece_count >= 29 at every ply!), and whose EVERY
//      legal capture C4 (63/63) has 0 PxP, 0 EP, 0 castles, preserves req_cr, min_nb>=4, min_lp>=9,
//      and matches oxp35_d1_c4_sigs.txt line-for-line!
#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using namespace stage3_audit;

static vector<string> split_pipe(const string& s) {
    vector<string> out;
    size_t i = 0;
    while (true) {
        size_t j = s.find('|', i);
        if (j == string::npos) { out.push_back(s.substr(i)); break; }
        out.push_back(s.substr(i, j - i));
        i = j + 1;
    }
    return out;
}

static vector<string> split_ws(const string& s) {
    vector<string> out;
    istringstream iss(s);
    string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

static bool boards_equal(const Position& a, const Position& b) {
    for (int c = 0; c < 2; c++)
        for (int pt = PAWN; pt <= KING; pt++)
            if (a.pieces((Color)c, (PieceType)pt) != b.pieces((Color)c, (PieceType)pt)) return false;
    return true;
}

static inline int j_sq(int s) { return s ^ 56; }
static inline string j_uci(const string& u) {
    int a = parse_square(u.substr(0, 2)), b = parse_square(u.substr(2, 2));
    return square_name(j_sq(a)) + square_name(j_sq(b)) + u.substr(4);
}
static inline uint8_t j_cr(uint8_t cr) {
    uint8_t o = 0;
    if (cr & CR_WK) o |= CR_BK;
    if (cr & CR_WQ) o |= CR_BQ;
    if (cr & CR_BK) o |= CR_WK;
    if (cr & CR_BQ) o |= CR_WQ;
    return o;
}
static inline Position j_pos(const Position& p) {
    Position r = Position::empty();
    for (int c = 0; c < 2; c++)
        for (int pt = PAWN; pt <= KING; pt++) {
            uint64_t m = p.pieces((Color)c, (PieceType)pt);
            while (m) { int s = std::countr_zero(m); m &= m - 1; r.put_piece(j_sq(s), (Color)(1 - c), (PieceType)pt); }
        }
    r.turn = (Color)(1 - (int)p.turn);
    r.castling = j_cr(p.castling);
    r.ep_square = NO_SQ;
    return r;
}

static string cr_str(uint8_t req) {
    string s;
    if (req & CR_WK) s += 'K';
    if (req & CR_WQ) s += 'Q';
    if (req & CR_BK) s += 'k';
    if (req & CR_BQ) s += 'q';
    return s.empty() ? "-" : s;
}

static void replay_4x_strict(const Position& target, uint8_t req,
                             const vector<string>& wf, const vector<string>& bf) {
    assert(!wf.empty() && !bf.empty());
    for (int st = 0; st < 2; st++) {
        const auto& seq = (st == 0) ? wf : bf;
        Position p = Position::startpos();
        p.turn = (st == 0) ? WHITE : BLACK;
        for (const string& u : seq) {
            Move m = Move::from_uci(u);
            assert(p.is_legal(m));
            p = p.push(m);
            assert(p.piece_count() >= 29); // STRICT ZERO 4th captures!
            assert(p.halfmove_clock < 150);
        }
        assert(p.piece_count() == 29);
        assert(boards_equal(p, target) && p.turn == target.turn &&
               (p.castling & req) == req && !p.has_legal_en_passant());
    }
    Position jt = j_pos(target);
    uint8_t jreq = j_cr(req);
    for (int st = 0; st < 2; st++) {
        const auto& seq = (st == 0) ? bf : wf;
        Position p = Position::startpos();
        p.turn = (st == 0) ? WHITE : BLACK;
        for (const string& u : seq) {
            Move m = Move::from_uci(j_uci(u));
            assert(p.is_legal(m));
            p = p.push(m);
            assert(p.piece_count() >= 29);
            assert(p.halfmove_clock < 150);
        }
        assert(p.piece_count() == 29);
        assert(boards_equal(p, jt) && p.turn == jt.turn &&
               (p.castling & jreq) == jreq && !p.has_legal_en_passant());
    }
}

int main() {
    auto t0 = chrono::steady_clock::now();
    const string BASE = "/Users/computer/checkmate-work/tracks/universal_wb/p5_domino_stage4/";

    // 1. Load 19,227 unique targets
    struct Target { int tid; string src; int lp; uint8_t req; string bfen; string tstr; Position pos; };
    vector<Target> targets;
    unordered_map<int, size_t> tid2idx;
    unordered_map<string, int> key2tid;
    {
        ifstream in(BASE + "postd_targets_19227.txt");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 9);
            int tid = stoi(p[0]);
            int lp = stoi(p[2]);
            uint8_t req = (uint8_t)stoi(p[3]);
            Position pos = Position::from_fen(p[7] + " " + p[8] + " " + cr_str(req) + " - 0 1");
            assert(pos.piece_count() == 29);
            PawnSig sg = compute_pawn_sig(pos);
            assert(sg.nb == 5 && sg.lp == lp);
            size_t idx = targets.size();
            targets.push_back({tid, p[1], lp, req, p[7], p[8], pos});
            assert(tid2idx.emplace(tid, idx).second);
            string k = to_string((int)req) + "|" + p[7] + "|" + p[8];
            assert(key2tid.emplace(k, tid).second);
        }
    }
    assert(targets.size() == 19227);

    // 2. Independently check 100% coverage of all 25,802 raw exits across all 4 raw files!
    long long raw_tot = 0, raw_511 = 0, raw_512 = 0, raw_513 = 0;
    unordered_set<int> raw_covered_tids;
    for (const string& fn : {"exits_py.txt", "exits_t48_b2.txt", "exits_t48_3c.txt", "exits_t48_3e.txt"}) {
        ifstream in(BASE + fn);
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 16);
            int nb = stoi(p[1]);
            int lp = stoi(p[2]);
            assert(nb == 5);
            auto ftoks = split_ws(p[15]);
            assert(ftoks.size() >= 2);
            string k = p[8] + "|" + ftoks[0] + "|" + ftoks[1];
            auto it = key2tid.find(k);
            assert(it != key2tid.end());
            raw_covered_tids.insert(it->second);
            raw_tot++;
            if (lp == 11) raw_511++;
            else if (lp == 12) raw_512++;
            else if (lp == 13) raw_513++;
            else assert(false);
        }
    }
    assert(raw_tot == 25802 && raw_511 == 6622 && raw_512 == 15674 && raw_513 == 3506);
    assert(raw_covered_tids.size() == 19227);

    // 3. Load & 4x-verify ALL 19,209 Depth-0 certificates in certs_postd_nb5.txt!
    struct CertD0 { int tid; uint8_t req; vector<string> wf, bf; };
    vector<CertD0> certs_d0;
    unordered_set<int> solved_d0;
    {
        ifstream in(BASE + "certs_postd_nb5.txt");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 9);
            int tid = stoi(p[0]);
            assert(tid2idx.count(tid) && solved_d0.insert(tid).second);
            const auto& T = targets[tid2idx[tid]];
            assert((uint8_t)stoi(p[3]) == T.req && p[4] == T.bfen && p[5] == T.tstr);
            certs_d0.push_back({tid, T.req, split_ws(p[7]), split_ws(p[8])});
        }
    }
    assert(certs_d0.size() == 19209);

    #pragma omp parallel for schedule(dynamic, 64)
    for (size_t i = 0; i < certs_d0.size(); i++) {
        const auto& C = certs_d0[i];
        const auto& T = targets[tid2idx[C.tid]];
        replay_4x_strict(T.pos, C.req, C.wf, C.bf);
    }

    // Check ALL (5,11) and ALL (5,13) are in solved_d0, and collect exact remaining 18 targets!
    vector<size_t> rem_idxs;
    int c511 = 0, c513 = 0;
    for (size_t i = 0; i < targets.size(); i++) {
        if (targets[i].lp == 11) { assert(solved_d0.count(targets[i].tid)); c511++; }
        if (targets[i].lp == 13) { assert(solved_d0.count(targets[i].tid)); c513++; }
        if (!solved_d0.count(targets[i].tid)) rem_idxs.push_back(i);
    }
    assert(c511 == 4545 && c513 == 2528 && rem_idxs.size() == 18);

    // 4. Load certs_postd_oxp35_d1.txt and oxp35_d1_c4_sigs.txt, and verify EVERY move of all 18 targets!
    struct CertD1 { int tid; string mv_uci; uint8_t req; string bfen; vector<string> wf, bf; };
    vector<CertD1> certs_d1;
    unordered_map<string, size_t> d1_map;
    {
        ifstream in(BASE + "certs_postd_oxp35_d1.txt");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 7);
            int tid = stoi(p[0]);
            string k = p[0] + "|" + p[1];
            assert(d1_map.emplace(k, certs_d1.size()).second);
            certs_d1.push_back({tid, p[1], (uint8_t)stoi(p[2]), p[3], split_ws(p[5]), split_ws(p[6])});
        }
    }
    unordered_map<string, string> c4_map;
    {
        ifstream in(BASE + "oxp35_d1_c4_sigs.txt");
        assert(in);
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto p = split_pipe(line);
            assert(p.size() == 10);
            string k = p[0] + "|" + p[1];
            assert(c4_map.emplace(k, line).second);
        }
    }

    int d1_quiet_seen = 0, d1_c4_seen = 0, d1_skip_cr = 0;
    vector<pair<Position, size_t>> d1_replay_jobs;
    for (size_t idx : rem_idxs) {
        const auto& T = targets[idx];
        assert(T.lp == 12 && T.pos.turn == BLACK && !T.pos.in_check() && !T.pos.is_checkmate());
        vector<Move> mvs;
        T.pos.generate_legal_moves(mvs);
        for (const Move& mv : mvs) {
            assert(!T.pos.is_castling(mv));
            string k = to_string(T.tid) + "|" + mv.to_uci();
            if (T.pos.is_capture(mv)) {
                assert(!T.pos.is_en_passant(mv));
                assert(!(T.pos.piece_type_at(mv.from) == PAWN && T.pos.piece_type_at(mv.to) == PAWN));
                Position Q = T.pos.push(mv);
                assert(Q.piece_count() == 28 && (Q.castling & T.req) == T.req);
                PawnSig s4 = compute_pawn_sig(Q);
                assert(s4.nb >= 4 && s4.lp >= 9);
                ostringstream exp;
                exp << T.tid << "|" << mv.to_uci() << "|" << (int)s4.nb << "|" << (int)s4.lp << "|"
                    << (int)s4.blocked_mask << "|" << (int)s4.triple_mask << "|" << (int)s4.quad_mask << "|"
                    << (int)s4.w_single_mask << "|" << (int)s4.b_single_mask << "|" << Q.fen();
                auto it = c4_map.find(k);
                assert(it != c4_map.end() && it->second == exp.str());
                d1_c4_seen++;
            } else {
                Position Sp = T.pos.push(mv);
                if ((Sp.castling & T.req) != T.req) { d1_skip_cr++; continue; }
                assert(!Sp.in_check() && !Sp.is_checkmate() && !Sp.has_legal_en_passant() && Sp.turn == WHITE);
                auto it = d1_map.find(k);
                assert(it != d1_map.end());
                const auto& C = certs_d1[it->second];
                string sbfen = Sp.fen(); sbfen = sbfen.substr(0, sbfen.find(' '));
                assert(C.req == T.req && C.bfen == sbfen);
                d1_replay_jobs.push_back({Sp, it->second});
                d1_quiet_seen++;
            }
        }
    }
    assert(d1_quiet_seen == (int)certs_d1.size() && d1_quiet_seen == 473);
    assert(d1_c4_seen == (int)c4_map.size() && d1_c4_seen == 63);

    #pragma omp parallel for schedule(dynamic, 16)
    for (size_t i = 0; i < d1_replay_jobs.size(); i++) {
        const auto& C = certs_d1[d1_replay_jobs[i].second];
        replay_4x_strict(d1_replay_jobs[i].first, C.req, C.wf, C.bf);
    }

    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "========================================================================\n";
    cout << "INDEPENDENT CLEAN-ROOM POST-D CERTIFICATE VERIFIER: PASS (" << fixed << setprecision(2) << dt << "s)\n";
    cout << "  Raw post-D nb=5 exits verified  : " << raw_tot << " (6,622 (5,11) + 15,674 (5,12) + 3,506 (5,13))\n";
    cout << "  Unique post-D targets covered   : " << targets.size() << " / 19227 (100.000%)\n";
    cout << "  Depth-0 verified (4x, >=29p)    : " << certs_d0.size() << " targets = " << (certs_d0.size() * 4)
         << " games (incl. 4545/4545 (5,11) & 2528/2528 (5,13))\n";
    cout << "  Depth-1 OXP35 (18 lp=12) quiet  : " << d1_quiet_seen << " / 473 exits = " << (d1_quiet_seen * 4)
         << " games (4x, >=29p, skip_cr=" << d1_skip_cr << ")\n";
    cout << "  Depth-1 OXP35 C4 captures exact : " << d1_c4_seen << " / 63 (0 PxP, 0 EP, 0 castles, min_nb>=4, min_lp>=9)\n";
    cout << "========================================================================\n";
    return 0;
}
