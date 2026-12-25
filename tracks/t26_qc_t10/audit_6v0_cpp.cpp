// SA-26 Clean-Room C++20 Audit of ALL 808 sample_6v0_games.txt (both W-win & B-win)
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>

using namespace clean_chess;

static std::string mirror_uci(const std::string& u) {
    std::string m = u;
    m[1] = static_cast<char>('1' + ('8' - u[1]));
    m[3] = static_cast<char>('1' + ('8' - u[3]));
    return m;
}

static bool replay_one(const std::vector<std::string>& ucis, Color expect_winner,
                       Position& out_end, int& peak_clock, int& peak_rep) {
    Position pos = Position::startpos();
    std::unordered_map<StateKey, int, StateKeyHash> seen;
    peak_clock = 0;
    peak_rep = 0;
    for (size_t i = 0; i < ucis.size(); ++i) {
        if (!pos.is_valid() || pos.is_checkmate() || pos.is_stalemate() ||
            pos.is_insufficient_material() || pos.is_seventyfive_moves() ||
            pos.halfmove_clock >= 150) return false;
        int rc = ++seen[pos.state_key()];
        peak_rep = std::max(peak_rep, rc);
        if (rc >= 5) return false;
        Move mv = Move::from_uci(ucis[i]);
        if (!pos.is_legal(mv)) return false;
        pos = pos.make_move_unchecked(mv);
        peak_clock = std::max(peak_clock, static_cast<int>(pos.halfmove_clock));
    }
    int rc = ++seen[pos.state_key()];
    peak_rep = std::max(peak_rep, rc);
    if (!pos.is_valid() || !pos.is_checkmate() || pos.turn != !expect_winner) return false;
    if (std::popcount(pos.occ_all) != 8) return false;
    if (std::popcount(pos.bb[expect_winner][PAWN - 1]) != 6) return false;
    if (std::popcount(pos.occ[!expect_winner]) != 1) return false;
    out_end = pos;
    return true;
}

int main() {
    std::ifstream fin("/Users/computer/checkmate-work/tracks/t10_depth_and_6p/sample_6v0_games.txt");
    if (!fin) { std::cerr << "FATAL: cannot open sample_6v0_games.txt\n"; return 1; }
    std::string line;
    int total = 0, max_cw = 0, max_cb = 0, max_rw = 0, max_rb = 0;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        int wk, bk, chk, csum;
        iss >> wk >> bk >> chk >> csum;
        std::vector<std::string> wmoves;
        std::string tok;
        while (iss >> tok) wmoves.push_back(tok);

        Position endw;
        int cw = 0, rw = 0;
        if (!replay_one(wmoves, WHITE, endw, cw, rw)) {
            std::cerr << "FATAL W-win replay fail on line " << total + 1 << "\n";
            return 1;
        }
        if (endw.king_square(WHITE) != wk || endw.king_square(BLACK) != bk ||
            endw.mailbox[chk] != int(PAWN)) {
            std::cerr << "FATAL W-win target mismatch on line " << total + 1 << "\n";
            return 1;
        }
        max_cw = std::max(max_cw, cw);
        max_rw = std::max(max_rw, rw);

        // Build mirrored Black-winning game
        char f = wmoves[0][0];
        std::vector<std::string> bmoves;
        bmoves.reserve(wmoves.size() + 3);
        bmoves.push_back("g1f3");
        bmoves.push_back(std::string(1, f) + "7" + std::string(1, f) + "6");
        bmoves.push_back("f3g1");
        bmoves.push_back(std::string(1, f) + "6" + std::string(1, f) + "5");
        for (size_t i = 1; i < wmoves.size(); ++i) bmoves.push_back(mirror_uci(wmoves[i]));

        Position endb;
        int cb = 0, rb = 0;
        if (!replay_one(bmoves, BLACK, endb, cb, rb)) {
            std::cerr << "FATAL B-win replay fail on line " << total + 1 << "\n";
            return 1;
        }
        if (endb.mirror().board_fen() != endw.board_fen()) {
            std::cerr << "FATAL mirror mismatch on line " << total + 1 << "\n";
            return 1;
        }
        max_cb = std::max(max_cb, cb);
        max_rb = std::max(max_rb, rb);
        total++;
    }
    std::cout << "CLEAN-ROOM C++20 6v0 SAMPLE AUDIT PASS: " << total << "/" << total
              << " W-win & B-win | Peak clock (W/B)=" << max_cw << "/" << max_cb
              << " | Peak rep (W/B)=" << max_rw << "/" << max_rb << "\n";
    return 0;
}
