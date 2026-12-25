#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <unordered_set>

using namespace clean_chess;

int main() {
    const std::string path = "/Users/computer/checkmate-work/tracks/t52_qc_t08/extremal_mates.pgn";
    auto games = parse_pgn_file(path);
    std::cout << "Replaying " << games.size() << " adversarial extremal games in clean_chess.hpp...\n";
    assert(games.size() == 9);
    std::unordered_set<std::string> seen;
    uint16_t max_hm = 0;
    int max_rep = 0;
    for (size_t i = 0; i < games.size(); ++i) {
        const auto& pg = games[i];
        Game g(Position::startpos());
        for (size_t m = 0; m < pg.san_moves.size(); ++m) {
            assert(!g.is_automatic_game_over());
            g.push(g.pos.parse_san(pg.san_moves[m]));
            if (m + 1 < pg.san_moves.size()) {
                assert(!g.pos.is_seventyfive_moves());
                assert(!g.is_fivefold_repetition());
                assert(!g.is_automatic_game_over());
            }
        }
        assert(g.pos.is_valid());
        assert(g.pos.is_checkmate());
        assert(!g.pos.is_seventyfive_moves() && !g.is_fivefold_repetition());
        assert(g.pos.pieces(PAWN) == 0);
        assert(g.pos.piece_count() == std::stoi(pg.headers.at("PieceCount")));
        assert(g.pos.board_fen() == pg.headers.at("TargetBoardFEN"));
        assert(seen.insert(g.pos.board_fen()).second);
        max_hm = std::max(max_hm, g.max_clock_seen);
        max_rep = std::max(max_rep, g.max_rep_seen);
        std::cout << "  [CLEAN PASS] " << pg.headers.at("Event")
                  << ": plies=" << g.ply_count
                  << ", max_hm=" << g.max_clock_seen
                  << ", final_hm=" << g.pos.halfmove_clock
                  << ", max_rep=" << g.max_rep_seen
                  << ", men=" << g.pos.piece_count() << "\n";
    }
    std::cout << "[CLEAN-ROOM EXTREMAL PASS] All " << games.size()
              << " extremal adversarial games verified! (global max_hm=" << max_hm
              << " < 150, global max_rep=" << max_rep << " < 5)\n";
    return 0;
}
