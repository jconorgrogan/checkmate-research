// Clean-room C++20 FIDE PGN + Game Verifier using clean_chess.hpp!
// Replays EVERY game from startpos, checking:
//   - 100% legal FIDE moves, zero captures (32 pieces throughout)
//   - halfmove_clock < 150 at EVERY ply, not 5-fold repetition, no premature automatic game over
//   - Final position is checkmate with 32 pieces and exact expected winner
#include <iostream>
#include <set>
#include <string>
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <pgn_file> [check_disjoint_wing=0|1]\n";
        return 1;
    }
    std::string path = argv[1];
    bool check_wing_disjoint = (argc >= 3 && std::string(argv[2]) == "1");
    auto games = clean_chess::parse_pgn_file(path);
    std::cout << "[CLEAN-ROOM] Loaded " << games.size() << " games from " << path << "\n";
    std::set<std::string> unique_fens;
    int max_plies = 0, max_clk = 0, max_rep = 0;
    int w_wins = 0, b_wins = 0;
    for (size_t gi = 0; gi < games.size(); ++gi) {
        const auto& pg = games[gi];
        clean_chess::Game g;
        for (size_t ply = 0; ply < pg.san_moves.size(); ++ply) {
            clean_chess::Move m = g.pos.parse_san(pg.san_moves[ply]);
            if (g.pos.is_capture(m)) {
                std::cerr << "FAIL game " << gi << " ply " << ply << ": CAPTURE " << pg.san_moves[ply] << "\n";
                return 2;
            }
            g.push(m);
            if (__builtin_popcountll(g.pos.occ_all) != 32) {
                std::cerr << "FAIL game " << gi << " ply " << ply << ": piece count != 32\n";
                return 3;
            }
            if (g.pos.halfmove_clock >= 150) {
                std::cerr << "FAIL game " << gi << " ply " << ply << ": halfmove_clock=" << g.pos.halfmove_clock << "\n";
                return 4;
            }
            if (g.max_rep_seen >= 5) {
                std::cerr << "FAIL game " << gi << " ply " << ply << ": 5-fold repetition!\n";
                return 5;
            }
            if (ply + 1 < pg.san_moves.size() && g.is_automatic_game_over()) {
                std::cerr << "FAIL game " << gi << " ply " << ply << ": premature automatic game over!\n";
                return 6;
            }
        }
        if (!g.pos.is_checkmate()) {
            std::cerr << "FAIL game " << gi << ": final position is NOT checkmate! FEN=" << g.pos.fen() << "\n";
            return 7;
        }
        if (check_wing_disjoint) {
            int wk = std::countr_zero(g.pos.bb[clean_chess::WHITE][clean_chess::KING - 1]);
            int bk = std::countr_zero(g.pos.bb[clean_chess::BLACK][clean_chess::KING - 1]);
            if (wk == clean_chess::E1 || wk == clean_chess::E8 || bk == clean_chess::E1 || bk == clean_chess::E8) {
                std::cerr << "FAIL game " << gi << ": king on e1/e8 (overlaps Wing)!\n";
                return 8;
            }
            bool ok_kings = ((wk == clean_chess::H1 && bk == clean_chess::H8) ||
                             (wk == clean_chess::A1 && bk == clean_chess::A8));
            if (!ok_kings) {
                std::cerr << "FAIL game " << gi << ": unexpected king squares wk=" << wk << " bk=" << bk << "\n";
                return 9;
            }
        }
        std::string res = g.outcome_string();
        if (res == "1-0") w_wins++;
        else if (res == "0-1") b_wins++;
        auto it = pg.headers.find("Result");
        if (it != pg.headers.end() && it->second != res) {
            std::cerr << "FAIL game " << gi << ": Result header " << it->second << " != " << res << "\n";
            return 10;
        }
        unique_fens.insert(g.pos.board_fen());
        max_plies = std::max(max_plies, g.ply_count);
        max_clk = std::max(max_clk, (int)g.max_clock_seen);
        max_rep = std::max(max_rep, g.max_rep_seen);
    }
    std::cout << "[CLEAN-ROOM PASS] " << games.size() << "/" << games.size()
              << " games VERIFIED (1-0=" << w_wins << ", 0-1=" << b_wins
              << ", unique_fens=" << unique_fens.size()
              << ", max_plies=" << max_plies
              << ", max_clock=" << max_clk
              << ", max_rep=" << max_rep << ")\n";
    return 0;
}
