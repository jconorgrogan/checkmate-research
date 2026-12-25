#ifdef NDEBUG
#error "Assertions MUST remain enabled!"
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <atomic>
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;

struct GameRec {
    std::string label;
    int start_turn; // 1=WHITE, 0=BLACK (python-chess convention)
    uint64_t req_rights_bb;
    int want_clk;
    std::string expected_bfen;
    int expected_turn;
    std::vector<std::string> moves;
};

int main(int argc, char** argv) {
    assert(argc == 2);
    std::ifstream in(argv[1]);
    assert(in && "Cannot open games file");
    std::vector<GameRec> games;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        GameRec g;
        ss >> g.label >> g.start_turn >> g.req_rights_bb >> g.want_clk >> g.expected_bfen >> g.expected_turn;
        std::string mv;
        while (ss >> mv) g.moves.push_back(mv);
        games.push_back(std::move(g));
    }

    auto t0 = std::chrono::steady_clock::now();
    std::atomic<int> max_mid_clk{0};
    std::atomic<int> max_rep{0};
    std::atomic<int> max_len{0};
    std::atomic<int> unres_drop_cnt{0};
    std::atomic<int> drop_home_cnt{0};
    std::atomic<int> castle_used_cnt{0};

    #pragma omp parallel for schedule(dynamic, 64)
    for (size_t i = 0; i < games.size(); ++i) {
        const auto& rec = games[i];
        Position start = Position::startpos();
        start.turn = (rec.start_turn == 1) ? WHITE : BLACK;
        assert(start.castling == CR_ALL);
        Game g(start);

        int local_max_clk = 0;
        int local_max_rep = 1;
        for (size_t k = 0; k < rec.moves.size(); ++k) {
            assert(!g.is_automatic_game_over());
            assert(g.pos.halfmove_clock < 150);
            assert(g.current_repetition_count() < 5);

            Move m = Move::from_uci(rec.moves[k]);
            assert(m.promo == NONE);
            assert(g.pos.is_legal(m));
            if (g.pos.is_castling(m)) castle_used_cnt++;
            g.push(m);
            assert((g.pos.castling_corners_bb() & rec.req_rights_bb) == rec.req_rights_bb);
            if (g.pos.halfmove_clock > local_max_clk) local_max_clk = g.pos.halfmove_clock;
            int rep = g.current_repetition_count();
            if (rep > local_max_rep) local_max_rep = rep;
            assert(rep < 5);
            assert(g.pos.halfmove_clock < 150);
        }
        assert(!g.is_automatic_game_over());
        assert(g.pos.is_valid());
        assert(g.pos.board_fen() == rec.expected_bfen);
        assert(g.pos.turn == ((rec.expected_turn == 1) ? WHITE : BLACK));
        assert((g.pos.castling_corners_bb() & rec.req_rights_bb) == rec.req_rights_bb);
        assert(g.pos.effective_ep_square() == NO_SQ);
        assert(g.pos.halfmove_clock == rec.want_clk);

        if (g.pos.castling != CR_ALL) unres_drop_cnt++;
        // Check unreserved rook right dropped while rook+king are back on home squares
        auto check_home = [&](CastlingRight cr, int rsq, int ksq, Color col) {
            if (!(g.pos.castling & cr)) {
                if (g.pos.piece_type_at(rsq) == ROOK && g.pos.color_at(rsq) == col &&
                    g.pos.piece_type_at(ksq) == KING && g.pos.color_at(ksq) == col) {
                    return true;
                }
            }
            return false;
        };
        if (check_home(CR_WQ, A1, E1, WHITE) || check_home(CR_WK, H1, E1, WHITE) ||
            check_home(CR_BQ, A8, E8, BLACK) || check_home(CR_BK, H8, E8, BLACK)) {
            drop_home_cnt++;
        }

        // Update atomics
        int prev = max_mid_clk.load();
        while (local_max_clk > prev && !max_mid_clk.compare_exchange_weak(prev, local_max_clk)) {}
        prev = max_rep.load();
        while (local_max_rep > prev && !max_rep.compare_exchange_weak(prev, local_max_rep)) {}
        int len = static_cast<int>(rec.moves.size());
        prev = max_len.load();
        while (len > prev && !max_len.compare_exchange_weak(prev, len)) {}
    }

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "CLEAN-ROOM C++20 (clean_chess.hpp) REPLAY PASS!\n"
              << "  total_games=" << games.size()
              << " max_mid_clk=" << max_mid_clk.load()
              << " max_rep=" << max_rep.load()
              << " max_len=" << max_len.load()
              << " castle_moves=" << castle_used_cnt.load()
              << " unres_drop=" << unres_drop_cnt.load()
              << " drop_but_home=" << drop_home_cnt.load()
              << " elapsed=" << sec << "s\n";
    return 0;
}
