// SA-66 Audit 3 (C++20 Clean-Room): Independent From-Scratch clean_chess.hpp Replayer
// for ALL 122 Depth-0 Certificates (488 full startpos replays incl. J-duals), calling full
// legal_moves() membership check at every ply, verifying exact 3 captures (0 4th-capture pruning),
// 0 castling, 0 promotions, 0 EP, 0 FIDE 75-move/5-fold draws, and exact (nb=5, lp=10).

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static vector<string> split_pipe(const string& s) {
    vector<string> out;
    size_t p = 0;
    while (true) {
        size_t q = s.find('|', p);
        if (q == string::npos) { out.push_back(trim(s.substr(p))); break; }
        out.push_back(trim(s.substr(p, q - p)));
        p = q + 1;
    }
    return out;
}

static vector<string> split_ws(const string& s) {
    vector<string> out; istringstream is(s); string w;
    while (is >> w) out.push_back(w);
    return out;
}

static pair<int, int> indep_nb_lp(const Position& p) {
    int nb = 0, lp = 0;
    for (int f = 0; f < 8; f++) {
        vector<int> wr, br;
        for (int r = 0; r < 8; r++) {
            int8_t pc = p.mailbox[r * 8 + f];
            if (pc == int8_t(PAWN)) wr.push_back(r);
            else if (pc == -int8_t(PAWN)) br.push_back(r);
        }
        if (wr.empty() || br.empty()) continue;
        int min_w = *min_element(wr.begin(), wr.end());
        int max_b = *max_element(br.begin(), br.end());
        if (min_w >= max_b) continue;
        int lw = 0, lb = 0;
        for (int r : wr) if (r < max_b) lw++;
        for (int r : br) if (r > min_w) lb++;
        nb++;
        lp += lw + lb;
    }
    return {nb, lp};
}

static string mirror_uci(const string& u) {
    assert(u.size() == 4);
    int fr = ((u[1] - '1') * 8 + (u[0] - 'a')) ^ 56;
    int to = ((u[3] - '1') * 8 + (u[2] - 'a')) ^ 56;
    return square_name(fr) + square_name(to);
}

static tuple<Position, int, int> replay_game(Color starter, const vector<string>& ucis) {
    Position pos = Position::startpos();
    pos.turn = starter;
    map<string, int> reps;
    auto rkey = [](const Position& x) {
        int eep = x.effective_ep_square();
        return x.board_fen() + " " + (x.turn == WHITE ? "w" : "b") + " " +
               to_string((int)x.castling) + " " + (eep == NO_SQ ? "-" : square_name(eep));
    };
    reps[rkey(pos)]++;
    int caps = 0, max_hm = 0, max_rep = 1;
    for (const string& u : ucis) {
        assert(!pos.is_checkmate() && !pos.is_stalemate());
        Move mv = Move::from_uci(u);
        assert(mv.promo == NONE);
        auto lm = pos.legal_moves();
        bool found = false;
        for (const Move& cand : lm) {
            if (cand == mv) { found = true; break; }
        }
        assert(found && "Move not in full legal_moves()!");
        assert(!pos.is_castling(mv));
        if (pos.is_capture(mv)) caps++;
        pos = pos.push(mv);
        max_hm = max<int>(max_hm, pos.halfmove_clock);
        assert(pos.halfmove_clock < 150);
        int rc = ++reps[rkey(pos)];
        max_rep = max(max_rep, rc);
        assert(rc < 5);
    }
    assert(caps == 3);
    assert(pos.piece_count() == 29);
    assert(!pos.is_checkmate() && !pos.is_stalemate());
    return {pos, max_hm, max_rep};
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/certs_122_29p10p.txt");
    assert(in);
    string line;
    int cnt = 0, replays = 0, max_hm = 0, max_rep = 0, max_len = 0;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        auto parts = split_pipe(line);
        assert(parts.size() == 9);
        assert(stoi(parts[0]) == cnt);
        Position tar = Position::from_fen(parts[4] + " 0 1");
        assert(tar.piece_count() == 29);
        assert(indep_nb_lp(tar) == make_pair(5, 10));
        assert(tar.effective_ep_square() == NO_SQ);

        auto w_ucis = split_ws(parts[7]);
        auto b_ucis = split_ws(parts[8]);
        max_len = max<int>(max_len, max(w_ucis.size(), b_ucis.size()));

        for (int st = 0; st < 2; st++) {
            auto [endp, hm, rp] = replay_game(st == 0 ? WHITE : BLACK, st == 0 ? w_ucis : b_ucis);
            max_hm = max(max_hm, hm); max_rep = max(max_rep, rp);
            assert(endp.board_fen() == tar.board_fen());
            assert(endp.turn == tar.turn);
            assert((endp.castling & tar.castling) == tar.castling);
            assert(endp.effective_ep_square() == NO_SQ);
            replays++;
        }
        Position jtar = tar.mirror();
        assert(indep_nb_lp(jtar) == make_pair(5, 10));
        for (int st = 0; st < 2; st++) {
            const auto& orig = (st == 0) ? w_ucis : b_ucis;
            vector<string> jucis;
            for (const auto& u : orig) jucis.push_back(mirror_uci(u));
            auto [endp, hm, rp] = replay_game(st == 0 ? BLACK : WHITE, jucis);
            max_hm = max(max_hm, hm); max_rep = max(max_rep, rp);
            assert(endp.board_fen() == jtar.board_fen());
            assert(endp.turn == jtar.turn);
            assert((endp.castling & jtar.castling) == jtar.castling);
            assert(endp.effective_ep_square() == NO_SQ);
            replays++;
        }
        cnt++;
    }
    assert(cnt == 122 && replays == 488 && max_hm == 51 && max_len == 66);
    cout << "SA-66 AUDIT 3 (C++20 clean_chess.hpp): PASS (" << cnt << "/122 targets, "
         << replays << "/488 full legal_moves() replays, 3 caps exact, max_hm=" << max_hm
         << ", max_rep=" << max_rep << ", max_len=" << max_len << ")\n";
    return 0;
}
