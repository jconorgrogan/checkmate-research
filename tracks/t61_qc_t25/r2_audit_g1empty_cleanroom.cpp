// r2_audit_g1empty_cleanroom.cpp
// Pure C++20 clean_chess.hpp replay of all 32 g1-EMPTY hub games (ZERO python-chess!).
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace std;
using namespace clean_chess;

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t61_qc_t25/r2_g1empty_games.tsv");
    if (!in) { cerr << "Cannot open r2_g1empty_games.tsv\n"; return 1; }
    string line;
    int total = 0, fails = 0, max_rep = 0, max_clk = 0;
    map<int, int> clk_dist;
    while (getline(in, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string zn, em_s, st_s, et_s, clk_s, exp_bfen, moves_str;
        getline(ss, zn, '\t');
        getline(ss, em_s, '\t');
        getline(ss, st_s, '\t');
        getline(ss, et_s, '\t');
        getline(ss, clk_s, '\t');
        getline(ss, exp_bfen, '\t');
        getline(ss, moves_str);
        Color starter = (stoi(st_s) == 1) ? WHITE : BLACK;
        Color end_turn = (stoi(et_s) == 1) ? WHITE : BLACK;
        int exp_clk = stoi(clk_s);
        total++;

        Position start = Position::startpos();
        start.turn = starter;
        Game g(start);
        stringstream ms(moves_str);
        string uci;
        bool ok = true;
        while (ms >> uci) {
            Move m = Move::from_uci(uci);
            if (!g.pos.is_legal(m)) { ok = false; cerr << "Illegal UCI " << uci << "\n"; break; }
            if (g.pos.is_capture(m)) { ok = false; cerr << "Capture " << uci << "\n"; break; }
            g.push(m);
            if (g.pos.in_check()) { ok = false; cerr << "Check after " << uci << "\n"; break; }
            if (g.is_automatic_game_over()) { ok = false; cerr << "Premature game over\n"; break; }
        }
        if (ok) {
            if (g.pos.board_fen() != exp_bfen) { ok = false; cerr << "FEN mismatch\n"; }
            if (g.pos.turn != end_turn) { ok = false; cerr << "Turn mismatch\n"; }
            if (g.pos.castling != 0xF) { ok = false; cerr << "Castling lost: " << (int)g.pos.castling << "\n"; }
            if (g.pos.has_legal_en_passant()) { ok = false; cerr << "EP leak\n"; }
            if ((int)g.pos.halfmove_clock != exp_clk) { ok = false; cerr << "Clock mismatch\n"; }
            if (g.max_rep_seen >= 5) { ok = false; cerr << "5-fold rep\n"; }
            max_rep = max(max_rep, g.max_rep_seen);
            max_clk = max(max_clk, (int)g.pos.halfmove_clock);
            clk_dist[(int)g.pos.halfmove_clock]++;
        }
        if (!ok) fails++;
    }
    cout << "CLEANROOM g1-EMPTY REPLAY: total=" << total << " fails=" << fails
         << " max_rep=" << max_rep << " max_clk=" << max_clk << " clk_dist={";
    bool first = true;
    for (auto &[k, v] : clk_dist) { if (!first) cout << ", "; cout << k << ":" << v; first = false; }
    cout << "}\n";
    return fails ? 1 : 0;
}
