// SA-61 Clean-Room C++20 Verifier for synthesized full-board startpos->target FIDE games
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;

static std::vector<std::string> split_tab(const std::string& line) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        size_t nxt = line.find('\t', pos);
        if (nxt == std::string::npos) { out.push_back(line.substr(pos)); break; }
        out.push_back(line.substr(pos, nxt - pos));
        pos = nxt + 1;
    }
    return out;
}

int main() {
    std::ifstream in("/Users/computer/checkmate-work/tracks/t61_qc_t25/synth_full_games.tsv");
    if (!in) { std::cerr << "Cannot open synth_full_games.tsv\n"; return 1; }
    std::string line;
    int ok = 0, fail = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto cols = split_tab(line);
        std::string lbl = cols[0];
        uint8_t req_cr = static_cast<uint8_t>(std::stoi(cols[3]));
        Color st = (std::stoi(cols[4]) == 1) ? WHITE : BLACK;
        Color tt = (std::stoi(cols[5]) == 1) ? WHITE : BLACK;
        std::string exp_bfen = cols[6];
        int exp_clk = std::stoi(cols[7]);
        std::istringstream iss(cols[8]);
        Position start = Position::startpos();
        start.turn = st;
        Game g(start);
        std::string uci;
        bool good = true;
        while (iss >> uci) {
            Move m = Move::from_uci(uci);
            if (!g.pos.is_legal(m) || g.pos.is_capture(m)) { good = false; break; }
            g.push(m);
            if (g.is_automatic_game_over()) { good = false; break; }
        }
        if (!good || g.pos.board_fen() != exp_bfen || g.pos.turn != tt ||
            (g.pos.castling & req_cr) != req_cr || g.pos.has_legal_en_passant() ||
            (int)g.pos.halfmove_clock != exp_clk || g.pos.halfmove_clock > 149 || g.max_rep_seen >= 5) {
            std::cerr << "FAIL " << lbl << "\n";
            fail++;
        } else {
            ok++;
            std::cout << "  [clean_chess PASS] " << lbl << ": plies=" << g.ply_count
                      << " clock=" << g.pos.halfmove_clock << "/149 max_rep=" << g.max_rep_seen
                      << " cr=" << g.pos.castling_fen() << " ep=0\n";
        }
    }
    std::cout << "Synthesized full-board FIDE games verified in clean_chess.hpp: " << ok << "/" << (ok + fail) << " (fail=" << fail << ")\n";
    return fail ? 1 : 0;
}
