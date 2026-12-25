#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <unordered_set>
#include <map>

using namespace clean_chess;

int main() {
    const std::string path = "/Users/computer/checkmate-work/tracks/t08_lower_bound/sample_mates.pgn";
    auto games = parse_pgn_file(path);
    std::cout << "Parsed " << games.size() << " games from " << path << "\n";
    if (games.size() != 200) {
        std::cerr << "FAIL: Expected 200 games, got " << games.size() << "\n";
        return 1;
    }

    std::unordered_set<std::string> seen_fens;
    uint64_t total_plies = 0;
    uint16_t global_max_hm = 0;
    uint16_t global_max_final_hm = 0;
    int global_max_rep = 0;
    std::map<std::pair<int, std::string>, int> by_nw;
    std::map<std::string, int> by_orient;
    std::map<std::string, int> by_cfg;
    std::map<std::string, int> by_a8;
    std::map<std::string, int> by_h7;

    for (size_t gi = 0; gi < games.size(); ++gi) {
        const auto& pg = games[gi];
        Game g(Position::startpos());
        if (pg.san_moves.empty()) {
            std::cerr << "FAIL: Game " << (gi + 1) << " has 0 moves\n";
            return 1;
        }
        for (size_t mi = 0; mi < pg.san_moves.size(); ++mi) {
            // Before final move, game must not already be over
            if (g.is_automatic_game_over()) {
                std::cerr << "FAIL: Game " << (gi + 1) << " already over before ply " << (mi + 1)
                          << " (hm=" << g.pos.halfmove_clock << ", rep=" << g.current_repetition_count() << ")\n";
                return 1;
            }
            Move mv;
            try {
                mv = g.pos.parse_san(pg.san_moves[mi]);
            } catch (const std::exception& e) {
                std::cerr << "FAIL: Game " << (gi + 1) << " ply " << (mi + 1)
                          << " SAN parse/legality error: " << e.what() << "\n";
                return 1;
            }
            g.push(mv);
            total_plies++;

            // Verify FIDE 75-move and 5-fold (with mate precedence on final ply)
            bool is_last = (mi + 1 == pg.san_moves.size());
            if (!is_last) {
                if (g.pos.is_seventyfive_moves()) {
                    std::cerr << "FAIL: Game " << (gi + 1) << " hit 75-move draw at ply " << (mi + 1) << "\n";
                    return 1;
                }
                if (g.is_fivefold_repetition()) {
                    std::cerr << "FAIL: Game " << (gi + 1) << " hit 5-fold rep at ply " << (mi + 1) << "\n";
                    return 1;
                }
                if (g.is_automatic_game_over()) {
                    std::cerr << "FAIL: Game " << (gi + 1) << " ended prematurely at ply " << (mi + 1)
                              << " outcome=" << g.outcome_string() << "\n";
                    return 1;
                }
            }
        }

        if (g.max_clock_seen > global_max_hm) global_max_hm = g.max_clock_seen;
        if (g.pos.halfmove_clock > global_max_final_hm) global_max_final_hm = g.pos.halfmove_clock;
        if (g.max_rep_seen > global_max_rep) global_max_rep = g.max_rep_seen;

        if (!g.pos.is_valid()) {
            std::cerr << "FAIL: Game " << (gi + 1) << " final position invalid\n";
            return 1;
        }
        if (!g.pos.is_checkmate()) {
            std::cerr << "FAIL: Game " << (gi + 1) << " final position is NOT checkmate: " << g.pos.fen() << "\n";
            return 1;
        }
        if (g.pos.is_seventyfive_moves() || g.is_fivefold_repetition()) {
            std::cerr << "FAIL: Game " << (gi + 1) << " final draw triggered\n";
            return 1;
        }
        if (g.pos.pieces(PAWN) != 0) {
            std::cerr << "FAIL: Game " << (gi + 1) << " has remaining pawns!\n";
            return 1;
        }
        int pc = g.pos.piece_count();
        int exp_pc = std::stoi(pg.headers.at("PieceCount"));
        if (pc != exp_pc || (pc != 28 && pc != 27 && pc != 26)) {
            std::cerr << "FAIL: Game " << (gi + 1) << " piece_count=" << pc << " exp=" << exp_pc << "\n";
            return 1;
        }
        std::string winner = pg.headers.at("Winner");
        Color exp_loser = (winner == "White") ? BLACK : WHITE;
        if (g.pos.turn != exp_loser) {
            std::cerr << "FAIL: Game " << (gi + 1) << " wrong winner\n";
            return 1;
        }
        std::string exp_res = (winner == "White") ? "1-0" : "0-1";
        if (g.outcome_string() != exp_res || pg.headers.at("Result") != exp_res || pg.termination_token != exp_res) {
            std::cerr << "FAIL: Game " << (gi + 1) << " result mismatch\n";
            return 1;
        }
        std::string bfen = g.pos.board_fen();
        if (bfen != pg.headers.at("TargetBoardFEN")) {
            std::cerr << "FAIL: Game " << (gi + 1) << " TargetBoardFEN mismatch\n";
            return 1;
        }
        if (std::stoi(pg.headers.at("FinalHalfmoveClock")) != g.pos.halfmove_clock) {
            std::cerr << "FAIL: Game " << (gi + 1) << " FinalHalfmoveClock header mismatch: header="
                      << pg.headers.at("FinalHalfmoveClock") << " actual=" << g.pos.halfmove_clock << "\n";
            return 1;
        }
        if (std::stoi(pg.headers.at("TotalPlies")) != g.ply_count) {
            std::cerr << "FAIL: Game " << (gi + 1) << " TotalPlies header mismatch\n";
            return 1;
        }
        if (!seen_fens.insert(bfen).second) {
            std::cerr << "FAIL: Game " << (gi + 1) << " DUPLICATE final board FEN: " << bfen << "\n";
            return 1;
        }

        by_nw[{pc, winner}]++;
        by_orient[pg.headers.at("Orientation")]++;
        by_cfg[pg.headers.at("BRConfig")]++;
        by_a8[pg.headers.at("A8Mode")]++;
        by_h7[pg.headers.at("H7Shield")]++;
    }

    std::cout << "[CLEAN-ROOM PASS] All " << games.size() << " games replayed cleanly!\n";
    std::cout << "  Total plies verified:      " << total_plies << "\n";
    std::cout << "  Pairwise distinct FENs:    " << seen_fens.size() << "\n";
    std::cout << "  Global max halfmove_clock: " << global_max_hm << " (< 150)\n";
    std::cout << "  Max final halfmove_clock:  " << global_max_final_hm << " (< 150)\n";
    std::cout << "  Global max repetition:     " << global_max_rep << " (< 5)\n";
    std::cout << "  By (pieces, winner):";
    for (auto& [k, v] : by_nw) std::cout << " (" << k.first << "," << k.second << ")=" << v;
    std::cout << "\n  By orientation:";
    for (auto& [k, v] : by_orient) std::cout << " " << k << "=" << v;
    std::cout << "\n  By BRConfig:";
    for (auto& [k, v] : by_cfg) std::cout << " " << k << "=" << v;
    std::cout << "\n  By A8Mode:";
    for (auto& [k, v] : by_a8) std::cout << " " << k << "=" << v;
    std::cout << "\n  By H7Shield:";
    for (auto& [k, v] : by_h7) std::cout << " " << k << "=" << v;
    std::cout << "\n";
    return 0;
}
