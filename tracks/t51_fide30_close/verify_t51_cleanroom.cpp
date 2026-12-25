// Independent Clean-Room C++20 Verifier for Track t51 (ZERO python-chess dependency!)
// Uses ONLY /Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp!
// Verifies:
//   [CR-1] All 72 standalone TRUE-KQkq games in bc36_fide.cert (36 Starter A clk=0 + 36 Starter B clk=1)
//   [CR-2] Explicit FIDE Art. 9.6.2 Ply-150 Checkmate Precedence unit test from TRUE startpos
//   [CR-3] Explicit bc36 verbatim 5-fold collision + iterative full-state loop erasure (max_rep == 1)
//   [CR-4] Explicit check-free 8-ply quiet sibling bridges (forward & reverse) for all 6 bc36 sibling pairs
//          (16<->17, 16<->19, 6<->7, 6<->9, 14<->15, 4<->5)
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

static uint8_t req_rights_of(const string &tag) {
    uint8_t r = 0;
    if (tag[0] == '1') r |= CR_BQ;
    else if (tag[0] == '2') r |= CR_BK;
    if (tag[1] == '1') r |= CR_WQ;
    else if (tag[1] == '2') r |= CR_WK;
    return r;
}

static bool is_non_mate_draw75(const Position &p) {
    return p.halfmove_clock >= 150 && !p.is_checkmate();
}

static Position startpos_with_stm(Color stm) {
    Position p = Position::startpos(); // TRUE KQkq!
    p.turn = stm;
    assert(p.castling == (CR_WK | CR_WQ | CR_BK | CR_BQ));
    return p;
}

int main() {
    cout << "=== [CR-1] Clean-Room TRUE-KQkq Replay of ALL 72 bc36_fide.cert Games ===\n";
    map<int, pair<string, string>> bc36_ref;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
        assert(in.good());
        int idx, row_i, old_clk; string tag, bfen;
        while (in >> idx >> row_i >> tag >> old_clk >> bfen) bc36_ref[row_i] = {tag, bfen};
        assert(bc36_ref.size() == 36);
    }

    int games = 0, clk0 = 0, clk1 = 0, max_mid_clk = 0, max_rep_seen = 0;
    map<int, set<int>> starters_seen;
    string game0_line1, game0_line2;
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fide.cert");
        assert(in.good());
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            int row_i, starter, exp_clk;
            string tag;
            ss >> row_i >> tag >> starter >> exp_clk;
            assert(bc36_ref.count(row_i));
            assert(bc36_ref[row_i].first == tag);
            assert(starter == 0 || starter == 1);
            assert(exp_clk == 0 || exp_clk == 1);

            vector<string> ucis;
            string u;
            while (ss >> u) ucis.push_back(u);
            assert(!ucis.empty());

            if (row_i == 230 && starter == 1) game0_line1 = line;
            if (row_i == 230 && starter == 0) game0_line2 = line;

            Position p = startpos_with_stm(starter ? WHITE : BLACK);
            unordered_map<StateKey, int, StateKeyHash> reps;
            reps[p.state_key()] = 1;
            for (const string &mv_s : ucis) {
                Move m = Move::from_uci(mv_s);
                assert(m.promo == NONE);
                assert(p.is_legal(m));
                assert(!p.is_checkmate() && !p.is_stalemate());
                assert(!is_non_mate_draw75(p));
                p = p.push(m);
                assert(!is_non_mate_draw75(p));
                max_mid_clk = max(max_mid_clk, (int)p.halfmove_clock);
                int rcnt = ++reps[p.state_key()];
                assert(rcnt < 5);
                max_rep_seen = max(max_rep_seen, rcnt);
            }
            assert(p.board_fen() == bc36_ref[row_i].second);
            assert(p.turn == BLACK);
            uint8_t req = req_rights_of(tag);
            assert((p.castling & req) == req);
            assert(p.effective_ep_square() == NO_SQ);
            assert((int)p.halfmove_clock == exp_clk);
            assert(!p.is_checkmate() && !p.is_stalemate());
            assert(!p.in_check(WHITE) && !p.in_check(BLACK));
            starters_seen[row_i].insert(starter);
            if (exp_clk == 0) clk0++; else clk1++;
            games++;
        }
    }
    assert(games == 72 && clk0 == 36 && clk1 == 36 && starters_seen.size() == 36);
    for (auto &[ri, st] : starters_seen) assert(st.size() == 2);
    cout << "  PASS: 72/72 TRUE-KQkq games verified (clk0=36, clk1=36, max_mid_clk=" << max_mid_clk
         << ", max_rep=" << max_rep_seen << ", 0 promos, 0 illegal, 0 ep, 0 terminal)\n";

    cout << "=== [CR-2] Explicit FIDE Art. 9.6.2 Ply-150 Checkmate Precedence Test ===\n";
    {
        Position pm = Position::startpos();
        for (auto &u : vector<string>{"e2e4", "f7f6", "d2d4", "g7g5", "a2a3"}) {
            Move m = Move::from_uci(u); assert(pm.is_legal(m)); pm = pm.push(m);
        }
        assert(pm.halfmove_clock == 0 && pm.turn == BLACK);
        unordered_map<StateKey, int, StateKeyHash> reps;
        reps[pm.state_key()] = 1;
        mt19937 rng(42);
        uint64_t ray_ban = bb_sq(D1) | bb_sq(E2) | bb_sq(F3) | bb_sq(G4) | bb_sq(H5);
        for (int step = 0; step < 149; step++) {
            auto lm = pm.legal_moves();
            vector<Move> cands;
            for (Move m : lm) {
                if (pm.is_capture(m)) continue;
                if (pm.piece_type_at(m.from) == PAWN) continue;
                if (pm.piece_type_at(m.from) == KING && pm.turn == BLACK) continue;
                if (m.from == D1 || (bb_sq(m.to) & ray_ban)) continue;
                Position nx = pm.push(m);
                if (nx.in_check(WHITE) || nx.in_check(BLACK)) continue;
                if (reps[nx.state_key()] >= 2) continue;
                // Keep d1h5# checkmate intact on every White-to-move ply!
                Position chk = nx; chk.turn = WHITE;
                Move mh5 = Move::from_uci("d1h5");
                if (!chk.is_legal(mh5) || !chk.push(mh5).is_checkmate()) continue;
                cands.push_back(m);
            }
            assert(!cands.empty());
            Move chosen = cands[rng() % cands.size()];
            pm = pm.push(chosen);
            reps[pm.state_key()]++;
        }
        assert(pm.halfmove_clock == 149 && pm.turn == WHITE);
        assert(!is_non_mate_draw75(pm));
        bool tested_draw = false;
        for (Move m : pm.legal_moves()) {
            if (!pm.is_capture(m) && pm.piece_type_at(m.from) != PAWN) {
                Position pd = pm.push(m);
                if (!pd.is_checkmate()) {
                    assert(pd.halfmove_clock == 150 && is_non_mate_draw75(pd));
                    tested_draw = true; break;
                }
            }
        }
        assert(tested_draw);
        Move mate_m = Move::from_uci("d1h5");
        assert(pm.is_legal(mate_m));
        pm = pm.push(mate_m);
        assert(pm.halfmove_clock == 150);
        assert(pm.is_checkmate());
        assert(!is_non_mate_draw75(pm));
        cout << "  PASS: Ply-150 checkmate `d1h5#` verified from TRUE startpos (clk=150, is_checkmate=1, draw75=0; non-mate ply 150 => draw75=1)\n";
    }

    cout << "=== [CR-3] Explicit bc36 Verbatim 5-Fold Collision + Iterative Loop-Erasure Test ===\n";
    {
        auto load_game = [](const string &line) -> pair<int, vector<string>> {
            istringstream ss(line);
            int ri, st, ec; string tag; ss >> ri >> tag >> st >> ec;
            vector<string> v; string u; while (ss >> u) v.push_back(u);
            return {st, v};
        };
        auto [stA, gA] = load_game(game0_line1);
        auto [stB, gB] = load_game(game0_line2);
        vector<string> S = {"a7a8", "d1c2", "a8a7"};
        for (int k = 0; k < 3; k++) { S.push_back("c2d1"); S.push_back("a7a8"); S.push_back("d1c2"); S.push_back("a8a7"); }

        auto run_reps = [](int st, const vector<string> &moves) {
            Position p = startpos_with_stm(st ? WHITE : BLACK);
            unordered_map<StateKey, int, StateKeyHash> r; r[p.state_key()] = 1;
            int mx = 1;
            for (auto &u : moves) {
                Move m = Move::from_uci(u); assert(p.is_legal(m)); p = p.push(m);
                mx = max(mx, ++r[p.state_key()]);
            }
            return make_pair(mx, p);
        };
        vector<string> gA_S = gA; gA_S.insert(gA_S.end(), S.begin(), S.end());
        vector<string> gB_S = gB; gB_S.insert(gB_S.end(), S.begin(), S.end());
        auto [repA, endA] = run_reps(stA, gA_S);
        auto [repB, endB] = run_reps(stB, gB_S);
        assert(repA == 4 && repB == 5);

        Position p = startpos_with_stm(stB ? WHITE : BLACK);
        vector<Position> hist = {p};
        vector<string> erased_moves;
        for (auto &u : gB_S) {
            Move m = Move::from_uci(u); assert(p.is_legal(m)); p = p.push(m);
            StateKey rk = p.state_key();
            int hit = -1;
            for (int j = 0; j < (int)hist.size(); j++) {
                if (hist[j].state_key() == rk) { hit = j; break; }
            }
            if (hit >= 0) {
                hist.resize(hit + 1);
                erased_moves.resize(hit);
                p = hist.back();
            } else {
                hist.push_back(p);
                erased_moves.push_back(u);
            }
        }
        auto [repE, endE] = run_reps(stB, erased_moves);
        assert(repE == 1);
        assert(endE.board_fen() == endA.board_fen() && endE.turn == endA.turn);
        assert(endE.halfmove_clock <= endB.halfmove_clock);
        cout << "  PASS: Verbatim G_A+S max_rep=" << repA << ", G_B+S max_rep=" << repB
             << " (5-fold!), Loop-Erased G_B+S max_rep=" << repE << " (len " << gB_S.size() << " -> " << erased_moves.size()
             << ", clk " << (int)endB.halfmove_clock << " -> " << (int)endE.halfmove_clock << ")\n";
    }

    cout << "=== [CR-4] Explicit Check-Free 8-Ply Sibling Bridges (Forward & Reverse) ===\n";
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
        vector<string> fens(36);
        int idx, ri, oc; string tag, bfen;
        while (in >> idx >> ri >> tag >> oc >> bfen) fens[idx] = bfen;

        vector<pair<int, int>> pairs = {{16, 17}, {16, 19}, {6, 7}, {6, 9}, {14, 15}, {4, 5}};
        vector<string> path_a8_b8 = {"a8b8", "d1c2", "b8b7", "c2c3", "b7b6", "c3c2", "b6b8", "c2d1"};
        vector<string> path_a8_a7 = {"a8b8", "d1c2", "b8b6", "c2c3", "b6b7", "c3c2", "b7a7", "c2d1"};
        for (auto [a, b] : pairs) {
            const auto &mv = (b == 19 || b == 9) ? path_a8_a7 : path_a8_b8;
            Position p = Position::from_fen(fens[a] + " b K - 0 1");
            assert(!p.in_check(WHITE) && !p.in_check(BLACK));
            for (auto &u : mv) {
                Move m = Move::from_uci(u); assert(p.is_legal(m) && !p.is_capture(m));
                p = p.push(m);
                assert(!p.in_check(WHITE) && !p.in_check(BLACK));
                assert(p.castling == CR_WK);
            }
            assert(p.board_fen() == fens[b] && p.turn == BLACK);

            Position pr = Position::from_fen(fens[b] + " b K - 0 1");
            vector<string> rev_mv = (b == 19 || b == 9)
                ? vector<string>{"a7b7", "d1c2", "b7b6", "c2c3", "b6b8", "c3c2", "b8a8", "c2d1"}
                : vector<string>{"b8b6", "d1c2", "b6b7", "c2c3", "b7b8", "c3c2", "b8a8", "c2d1"};
            for (auto &u : rev_mv) {
                Move m = Move::from_uci(u); assert(pr.is_legal(m) && !pr.is_capture(m));
                pr = pr.push(m);
                assert(!pr.in_check(WHITE) && !pr.in_check(BLACK));
                assert(pr.castling == CR_WK);
            }
            assert(pr.board_fen() == fens[a] && pr.turn == BLACK);
            cout << "  PASS: idx=" << a << " <-> idx=" << b << " check-free 8-ply quiet bridge verified (both directions!)\n";
        }
    }

    cout << "=== [CR-5] Explicit tag=12 -> tag=02 4-Ply Bridges & Quiet O-O-O Witnesses ===\n";
    {
        ifstream in("/Users/computer/checkmate-work/tracks/t18_fide_30p/bc36_fens");
        vector<string> fens(36);
        int idx, ri, oc; string tag, bfen;
        while (in >> idx >> ri >> tag >> oc >> bfen) fens[idx] = bfen;

        vector<pair<int, int>> bridges12 = {{20, 4}, {21, 6}, {22, 14}, {23, 16}};
        vector<string> b4 = {"a8b8", "d1c2", "b8a8", "c2d1"};
        for (auto [a, b] : bridges12) {
            assert(fens[a] == fens[b]);
            Position p = Position::from_fen(fens[a] + " b Kq - 0 1");
            for (auto &u : b4) {
                Move m = Move::from_uci(u); assert(p.is_legal(m) && !p.is_capture(m));
                p = p.push(m);
                assert(!p.in_check(WHITE) && !p.in_check(BLACK));
            }
            assert(p.board_fen() == fens[b] && p.turn == BLACK && p.castling == CR_WK && p.halfmove_clock == 4);
            cout << "  PASS: tag=12 idx=" << a << " -> tag=02 idx=" << b << " check-free 4-ply bridge verified (clk=4, Kq->K)\n";
        }

        // Verify quiet O-O-O reachability (ply 7 on a6=0, ply 9 on a6=1) across ALL 8/8 tag=12 boards (idx=20..27):
        vector<string> ooo_a6_0 = {"c8a6", "d1c2", "d8b8", "c2d1", "b8b7", "d1c2", "e8c8"};
        vector<string> ooo_a6_1 = {"c8b7", "d1c2", "d8c8", "c2d1", "c8b8", "d1c2", "b8a7", "c2d1", "e8c8"};
        for (int i = 20; i <= 27; i++) {
            Position p = Position::from_fen(fens[i] + " b Kq - 0 1");
            bool has_a6 = (p.pieces(BLACK, PAWN) & bb_sq(A6)) != 0;
            const auto &seq = has_a6 ? ooo_a6_1 : ooo_a6_0;
            for (size_t k = 0; k < seq.size(); k++) {
                Move m = Move::from_uci(seq[k]);
                assert(p.is_legal(m) && !p.is_capture(m));
                if (k + 1 == seq.size()) assert(p.is_castling(m));
                p = p.push(m);
            }
            assert(p.castling == CR_WK && p.king_square(BLACK) == C8 && (p.pieces(BLACK, ROOK) & bb_sq(D8)));
            assert(p.halfmove_clock == seq.size());
        }
        cout << "  PASS: All 8/8 tag=12 boards (idx=20..27) quiet O-O-O witnesses verified (7 plies a6=0, 9 plies a6=1, CR_WK preserved)\n";
    }

    cout << "ALL CLEAN-ROOM C++20 CHECKS PASSED 100% (EXIT 0)!\n";
    return 0;
}
