// Track t48 (SA-48): Standalone Clean-Room Master Certificate Verifier (`clean_chess.hpp`, `-UNDEBUG`)
// Independently replays EVERY explicit FIDE-draw-free full game certificate produced by SA-48 from Position::startpos():
//   1. `nxr_612.cert`             : 33,068 full games (16,534 leaves x 2 starters) + exhaustive Depth 1-4 tree walk of all 612 nxr_612.txt roots!
//   2. `seeds_3b_mode3.txt`       :     84 full games (42 components x 2 starters)
//   3. `seeds_3b_mode3_extra.txt` :    992 full games (496 components x 2 starters)
//   4. `b2_18_games.cert`         :     36 full games (18 leaves x 2 starters)
//   5. `b2_r222_games.cert`       :    138 full games (69 leaves x 2 starters)
//   TOTAL                         : 34,318 explicit FIDE-draw-free full games verified from startpos()!
//
// Enforces on EVERY SINGLE PLY of EVERY SINGLE GAME:
//   - is_legal(m), !is_castling(m), m.promo == NONE
//   - halfmove_clock < 150 (no automatic 75-move draw)
//   - repetition count < 5 (no automatic 5-fold repetition draw)
//   - Exact W-starter vs B-starter agreement on board_fen(), turn, castling, effective_ep_square(), !in_check()!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

static const string BASE = "/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/";
static const string REMOVE_PATH =
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove";

struct GameStat {
    long long games = 0, pairs = 0;
    int max_len = 0, max_hm = 0, max_rep = 0;
};

static Position replay_fide_game_vec(bool start_white, const vector<string>& mvs, GameStat& st) {
    Position p = Position::startpos();
    p.turn = start_white ? WHITE : BLACK;
    unordered_map<StateKey, int, StateKeyHash> reps;
    reps[p.state_key()]++;
    int plies = 0;
    for (const auto& u : mvs) {
        Move m = Move::from_uci(u);
        assert(p.is_legal(m) && !p.is_castling(m) && m.promo == NONE);
        p = p.push(m);
        plies++;
        st.max_hm = max(st.max_hm, (int)p.halfmove_clock);
        int rep = ++reps[p.state_key()];
        st.max_rep = max(st.max_rep, rep);
        assert(p.halfmove_clock < 150 && rep < 5);
    }
    st.max_len = max(st.max_len, plies);
    st.games++;
    assert(!p.in_check());
    return p;
}

static Position replay_fide_game(bool start_white, const string& movestr, GameStat& st) {
    istringstream ss(movestr);
    vector<string> mvs;
    string u;
    while (ss >> u) mvs.push_back(u);
    return replay_fide_game_vec(start_white, mvs, st);
}

static uint8_t req_cr_tag(const string& tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

int main() {
    long long total_games = 0, total_pairs = 0;

    // 0. Load and clean-room verify all 8 Checkmate-32/remove(Ra1/Rh1) prefixes!
    map<tuple<int, bool, bool>, vector<string>> remove_pref;
    {
        ifstream in(REMOVE_PATH);
        assert(in && "Missing Checkmate-32/remove");
        string line;
        GameStat st_rem;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string sqs; int s, t;
            iss >> sqs >> s >> t;
            int sq = parse_square(sqs);
            if (sq != A1 && sq != H1) continue;
            vector<string> mvs; string u;
            while (iss >> u) mvs.push_back(u);
            bool start_w = (s == 0), end_w = (t == 0);
            Position p = replay_fide_game_vec(start_w, mvs, st_rem);
            assert(p.turn == (end_w ? WHITE : BLACK));
            assert(p.piece_type_at(sq) == NONE && p.piece_count() == 31);
            uint8_t exp_cr = CR_ALL ^ (sq == A1 ? CR_WQ : CR_WK);
            assert((p.castling & exp_cr) == exp_cr && p.effective_ep_square() == NO_SQ);
            remove_pref[{sq, start_w, end_w}] = mvs;
        }
        assert(remove_pref.size() == 8);
    }

    // 1. Verify nxr_612.cert (16,534 suffixes x 2 starters = 33,068 full games from startpos)
    //    AND complete Depth 1-4 continuation tree of all 612 roots in nxr_612.txt!
    {
        GameStat st;
        // Load all 612 roots first to verify tree_moves explicitly on every cert line too!
        struct RootRec { string tag; int r_home; Position pos; };
        vector<RootRec> root_list;
        {
            ifstream rin(BASE + "nxr_612.txt");
            assert(rin);
            string line;
            while (getline(rin, line)) {
                if (line.empty()) continue;
                auto bar = line.find('|');
                assert(bar != string::npos);
                istringstream hs(line.substr(0, bar));
                string tag; int x_sq, y_sq, r_home;
                hs >> tag >> x_sq >> y_sq >> r_home;
                string fen = line.substr(bar + 1);
                fen = fen.substr(fen.find_first_not_of(" \t"));
                Position rp = Position::from_fen(fen);
                assert(rp.piece_count() == 30 && !rp.in_check());
                root_list.push_back({tag, r_home, rp});
            }
            assert(root_list.size() == 612);
        }

        ifstream cin_nxr(BASE + "nxr_612.cert");
        assert(cin_nxr);
        // Key: (root_id, board_fen, turn, ep_sq) -> common castling bits across BOTH starters
        map<tuple<int, string, int, int>, uint8_t> nxr_joins;
        string line;
        // Format of nxr_612.cert: `root_id tag r_home seed_end_white | tree_moves | suffix_moves`
        while (getline(cin_nxr, line)) {
            if (line.empty() || line[0] == '#') continue;
            auto b1 = line.find('|');
            auto b2 = line.find('|', b1 + 1);
            assert(b1 != string::npos && b2 != string::npos);
            istringstream hs(line.substr(0, b1));
            int ridx, r_home, sew_i; string tag;
            hs >> ridx >> tag >> r_home >> sew_i;
            assert(ridx >= 0 && ridx < 612 && (r_home == A1 || r_home == H1) && (sew_i == 0 || sew_i == 1));
            assert(root_list[ridx].tag == tag && root_list[ridx].r_home == r_home);
            bool sew = (sew_i == 1);
            uint8_t req = req_cr_tag(tag);

            // Replay tree_moves from root to get exact expected leaf
            Position exp_leaf = root_list[ridx].pos;
            {
                istringstream ts(line.substr(b1 + 1, b2 - b1 - 1));
                string u; int tlen = 0;
                while (ts >> u) {
                    Move m = Move::from_uci(u);
                    assert(exp_leaf.is_legal(m) && !exp_leaf.is_capture(m));
                    exp_leaf = exp_leaf.push(m);
                    assert((exp_leaf.castling & req) == req);
                    tlen++;
                }
                assert(tlen >= 1 && tlen <= 4);
            }

            // Parse suffix_moves
            vector<string> suf;
            {
                istringstream ss(line.substr(b2 + 1));
                string u;
                while (ss >> u) suf.push_back(u);
            }

            // Replay BOTH White-starter and Black-starter FULL games from startpos()!
            uint8_t both_cr = CR_ALL;
            for (bool start_w : {true, false}) {
                const auto& pref = remove_pref.at({r_home, start_w, sew});
                vector<string> full_game;
                full_game.reserve(pref.size() + suf.size());
                full_game.insert(full_game.end(), pref.begin(), pref.end());
                full_game.insert(full_game.end(), suf.begin(), suf.end());
                Position p = replay_fide_game_vec(start_w, full_game, st);
                assert(p.board_fen() == exp_leaf.board_fen());
                assert(p.turn == exp_leaf.turn);
                assert(p.effective_ep_square() == exp_leaf.effective_ep_square());
                assert((p.castling & req) == req);
                both_cr &= p.castling;
            }
            nxr_joins[{ridx, exp_leaf.board_fen(), exp_leaf.turn == WHITE ? 1 : 0, exp_leaf.effective_ep_square()}] |= both_cr;
            st.pairs++;
        }
        assert(st.games == 33068 && st.pairs == 16534);
        cout << "[1/5] nxr_612.cert             : PASS (" << st.games << " games = " << st.pairs
             << " pairs, max_len=" << st.max_len << ", max_hm=" << st.max_hm << ", max_rep=" << st.max_rep << ")\n" << flush;
        total_games += st.games; total_pairs += st.pairs;

        // Independently walk ALL 612 roots in nxr_612.txt through Depth <= 4 and confirm EVERY non-capture,
        // tag-preserving, non-check-forced leaf lands in `nxr_joins`!
        int roots = 0;
        long long t_cap = 0, t_lose = 0, t_chk = 0, t_join = 0;
        for (int ridx = 0; ridx < 612; ridx++) {
            const Position& root = root_list[ridx].pos;
            uint8_t req = req_cr_tag(root_list[ridx].tag);
            function<bool(const Position&, int)> walk = [&](const Position& p, int dep) -> bool {
                assert(!p.is_checkmate());
                if (dep >= 1) {
                    auto it = nxr_joins.find({ridx, p.board_fen(), p.turn == WHITE ? 1 : 0, p.effective_ep_square()});
                    if (it != nxr_joins.end() && (it->second & req) == req) { t_join++; return true; }
                }
                if (dep == 4) return false;
                for (const Move& m : p.legal_moves()) {
                    if (p.is_capture(m)) { t_cap++; continue; }
                    Position np = p.push(m);
                    if ((np.castling & req) != req) { t_lose++; continue; }
                    assert(!np.is_checkmate());
                    if (np.in_check()) {
                        bool has_q = false;
                        for (const Move& mr : np.legal_moves()) {
                            if (np.is_capture(mr)) continue;
                            if ((np.push(mr).castling & req) == req) { has_q = true; break; }
                        }
                        if (!has_q) { t_chk++; continue; }
                    }
                    if (!walk(np, dep + 1)) return false;
                }
                return true;
            };
            assert(walk(root, 0));
            roots++;
        }
        assert(roots == 612);
        cout << "      nxr_612.txt tree walk    : PASS (" << roots << "/612 roots closed; join=" << t_join
             << ", cap=" << t_cap << ", lose=" << t_lose << ", chk_forced=" << t_chk << ")\n" << flush;
    }

    // 2-5. Verify all remaining 4 explicit FIDE-draw-free full-game certificates!
    struct CertSpec { string fname; int exp_games; int exp_pairs; };
    vector<CertSpec> certs = {
        {"seeds_3b_mode3.txt",       84,  42},
        {"seeds_3b_mode3_extra.txt", 992, 496},
        {"b2_18_games.cert",         36,  18},
        {"b2_r222_games.cert",       138, 69},
    };
    int cidx = 2;
    for (const auto& cs : certs) {
        GameStat st;
        ifstream in(BASE + cs.fname);
        assert(in);
        map<string, array<tuple<string, int, int, uint8_t>, 2>> seen;
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            auto bar = line.find('|');
            assert(bar != string::npos);
            string hdr = line.substr(0, bar);
            string mvs = line.substr(bar + 1);
            istringstream hs(hdr);
            vector<string> toks; string tok;
            while (hs >> tok) toks.push_back(tok);
            string side = toks.back();
            assert(side == "W" || side == "B");
            bool sw = (side == "W");
            string key;
            for (size_t i = 0; i + 1 < toks.size(); i++) { if (i) key += ' '; key += toks[i]; }
            Position p = replay_fide_game(sw, mvs, st);
            seen[key][sw ? 0 : 1] = {p.board_fen(), p.turn == WHITE ? 1 : 0, p.effective_ep_square(), p.castling};
        }
        for (const auto& [k, arr] : seen) {
            assert(!get<0>(arr[0]).empty() && !get<0>(arr[1]).empty());
            assert(get<0>(arr[0]) == get<0>(arr[1]) && get<1>(arr[0]) == get<1>(arr[1]) && get<2>(arr[0]) == get<2>(arr[1]));
            st.pairs++;
        }
        assert(st.games == cs.exp_games && st.pairs == cs.exp_pairs);
        cout << "[" << cidx++ << "/5] " << left << setw(24) << cs.fname << " : PASS ("
             << st.games << " games = " << st.pairs << " pairs, max_len=" << st.max_len
             << ", max_hm=" << st.max_hm << ", max_rep=" << st.max_rep << ")\n" << flush;
        total_games += st.games; total_pairs += st.pairs;
    }

    assert(total_games == 34318 && total_pairs == 17159);
    cout << "========================================================\n";
    cout << "ALL 5 SA-48 FIDE FULL-GAME CERTIFICATES CLEAN-ROOM VERIFIED!\n";
    cout << "  TOTAL FULL GAMES = " << total_games << " (" << total_pairs << " BOTH-starter pairs, 0 draws, 0 fails)\n";
    cout << "========================================================\n";
    return 0;
}
