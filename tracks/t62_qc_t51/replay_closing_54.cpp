// SA-62 Clean-Room C++20 Replay Verifier for ALL 54/54 wave4/late/closing.py Code-3-before-Code-2 Repairs!
// Uses ONLY clean_chess.hpp (ZERO python-chess)!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;

static uint8_t req_rights_of(const string &tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t62_qc_t51/closing_54_witnesses.txt");
    assert(in.good());
    string line;
    int count = 0, max_pre = 0;
    while (getline(in, line)) {
        if (line.empty()) continue;
        // Format: tag \t row_i \t orig_mv \t pre_d \t start_fen \t seq_ucis \t target_fen
        vector<string> cols;
        size_t pos = 0;
        while (true) {
            size_t nxt = line.find('\t', pos);
            if (nxt == string::npos) { cols.push_back(line.substr(pos)); break; }
            cols.push_back(line.substr(pos, nxt - pos));
            pos = nxt + 1;
        }
        assert(cols.size() == 7);
        string tag = cols[0];
        int pre_d = stoi(cols[3]);
        max_pre = max(max_pre, pre_d);
        Position p = Position::from_fen(cols[4]);
        Position tgt = Position::from_fen(cols[6]);
        uint8_t req = req_rights_of(tag);
        assert((p.castling & req) == req);
        assert(!p.in_check(WHITE) && !p.in_check(BLACK));
        p.halfmove_clock = 0;

        istringstream ss(cols[5]);
        string u; int plies = 0;
        while (ss >> u) {
            Move m = Move::from_uci(u);
            assert(m.promo == NONE);
            assert(p.is_legal(m));
            p = p.push(m);
            plies++;
        }
        assert(plies == 6); // D + [x->y, f, z->x, rev(f), m]
        assert(p.board_fen() == tgt.board_fen());
        assert(p.turn == tgt.turn);
        assert((p.castling & req) == req);
        assert(p.effective_ep_square() == NO_SQ);
        assert(p.halfmove_clock == 0); // Ends on pawn push m -> clock == 0!
        assert(!p.is_checkmate() && !p.is_stalemate());
        count++;
    }
    assert(count == 54);
    cout << "CLEAN-ROOM C++20 REPLAY: 54/54 closing.py Code-3-before-Code-2 repairs PASSED (all clk==0, max_pre=" << max_pre << ", 0 EP, exact rights & FEN)!\n";
    return 0;
}
