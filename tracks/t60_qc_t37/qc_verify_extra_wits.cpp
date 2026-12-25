#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace clean_chess;
int main(int argc, char** argv) {
    int tot = 0, fail = 0;
    for (int fi = 1; fi < argc; ++fi) {
        std::ifstream in(argv[fi]);
        std::string line;
        int ft = 0, ff = 0;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            size_t t1 = line.find('\t'), t2 = line.find('\t', t1 + 1);
            std::string inv = line.substr(0, t1);
            std::string exp_fen = line.substr(t1 + 1, t2 - t1 - 1);
            std::istringstream iss(line.substr(t2 + 1));
            std::vector<std::string> mvs;
            std::string u;
            while (iss >> u) { for (char &c : u) c = (char)std::tolower((unsigned char)c); mvs.push_back(u); }
            auto run = [&](const std::vector<std::string>& seq, Game &g) {
                g = Game();
                for (size_t i = 0; i < seq.size(); ++i) {
                    if (g.is_automatic_game_over()) return false;
                    auto m = Move::from_uci(seq[i]);
                    if (!g.pos.is_legal(m)) return false;
                    g.push(m);
                    if (i + 1 < seq.size() && (g.is_automatic_game_over() || g.pos.halfmove_clock >= 150 || g.current_repetition_count() >= 5)) return false;
                }
                return g.pos.is_checkmate() && g.pos.halfmove_clock <= 150;
            };
            Game gw, gb;
            bool ok = run(mvs, gw);
            if (ok) {
                Position exp = Position::from_fen(exp_fen);
                ok = (gw.pos.board_fen() == exp.board_fen() && gw.pos.turn == exp.turn && gw.pos.castling == exp.castling);
            }
            if (ok) {
                char f0 = mvs[0][0];
                std::vector<std::string> bm = {"g1f3", std::string(1,f0)+"7"+f0+"6", "f3g1", std::string(1,f0)+"6"+f0+"5"};
                for (size_t i = 1; i < mvs.size(); ++i) bm.push_back(Move::from_uci(mvs[i]).mirror().to_uci());
                ok = run(bm, gb) && gb.pos.turn == WHITE &&
                     gb.pos.mirror().board_fen() == gw.pos.board_fen() &&
                     gb.pos.mirror().castling == gw.pos.castling;
            }
            ft++; tot++;
            if (!ok) { ff++; fail++; std::cout << "FAIL " << argv[fi] << " " << inv << " " << exp_fen << "\n"; }
        }
        std::cout << "CLEAN-ROOM REPLAY [" << argv[fi] << "]: games=" << ft << " (W+B=" << (2*ft) << ") FAIL=" << ff << "\n";
    }
    std::cout << "EXTRA WITNESSES TOTAL: " << tot << " (W+B=" << (2*tot) << ") FAIL=" << fail << "\n";
    return fail ? 1 : 0;
}
