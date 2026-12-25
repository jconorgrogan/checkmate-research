// SA-33 Clean-Room C++20 Verifier for sequence_nofile_16498.uci (D_nofile >= 16,499)
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <unordered_map>

using namespace clean_chess;

int main() {
    std::ifstream in("/Users/computer/checkmate-work/tracks/t33_exact_depth/sequence_nofile_16498.uci");
    if (!in) { std::cerr << "FATAL: cannot open sequence_nofile_16498.uci\n"; return 1; }
    std::string start_fen;
    std::getline(in, start_fen);
    std::vector<std::string> ucis;
    std::string line;
    while (std::getline(in, line)) ucis.push_back(line);

    Position pos = Position::from_fen(start_fen);
    if (!pos.is_valid() || pos.castling != CR_NONE || pos.ep_square != NO_SQ || pos.halfmove_clock != 0) {
        std::cerr << "FATAL: bad start\n"; return 1;
    }
    if (std::popcount(pos.occ_all) != 32) { std::cerr << "FATAL: start men != 32\n"; return 1; }

    std::unordered_map<StateKey, int, StateKeyHash> rep;
    int peak_rep = 0, resets = 0, noncap = 0, caps = 0, promos = 0, switches = 0, last_t = -1;
    std::map<int, int> gaps;

    for (size_t i = 0; i < ucis.size(); ++i) {
        int ply = int(i) + 1;
        if (!pos.is_valid() || pos.is_checkmate() || pos.is_stalemate() ||
            pos.is_insufficient_material() || pos.is_seventyfive_moves() ||
            pos.halfmove_clock >= 150) {
            std::cerr << "FATAL pre-ply " << ply << "\n"; return 1;
        }
        int rc = ++rep[pos.state_key()];
        peak_rep = std::max(peak_rep, rc);
        if (rc >= 5) { std::cerr << "FATAL 5-fold at " << ply << "\n"; return 1; }

        Move mv = Move::from_uci(ucis[i]);
        if (!pos.is_legal(mv)) { std::cerr << "FATAL illegal " << ucis[i] << " at " << ply << "\n"; return 1; }
        bool is_cap = pos.is_capture(mv);
        bool is_pawn = (pos.piece_type_at(mv.from) == PAWN);
        if (mv.promo != NONE) promos++;
        if (is_cap || is_pawn) {
            resets++;
            gaps[pos.halfmove_clock]++;
            if (last_t != -1 && last_t != int(pos.turn)) switches++;
            last_t = int(pos.turn);
            if (is_cap) caps++; else noncap++;
        }
        pos = pos.make_move_unchecked(mv);
    }
    int rcf = ++rep[pos.state_key()];
    peak_rep = std::max(peak_rep, rcf);
    if (!pos.is_valid() || !pos.is_checkmate() || pos.turn != BLACK || pos.is_seventyfive_moves() ||
        pos.halfmove_clock != 150 || std::popcount(pos.occ_all) != 5 ||
        pos.mailbox[A8] != -int(BISHOP) || pos.mailbox[B7] != -int(PAWN)) {
        std::cerr << "FATAL final check failed: " << pos.fen() << "\n"; return 1;
    }
    std::cout << "CLEAN-ROOM C++20 16,498-PLY AUDIT PASS!\n";
    std::cout << "  Plies: " << ucis.size() << " | Resets: " << resets << " (" << noncap << " non-cap + "
              << caps << " caps; " << promos << " promos) | Switches: " << switches << "\n";
    std::cout << "  Gaps:";
    for (auto [g, c] : gaps) std::cout << " {" << g << ": " << c << "}";
    std::cout << " | Peak rep: " << peak_rep << " | Final FEN: " << pos.fen() << "\n";
    return 0;
}
