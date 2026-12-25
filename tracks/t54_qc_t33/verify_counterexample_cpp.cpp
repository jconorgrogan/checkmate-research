// Clean-room C++20 verification of SA-54's constructive counterexample to SA-33 Theorem 2 Item 1
// (W = 77 > 76 = 88 - p_fin - 5*h_hom, R = 103 > 102 = 120 - m - p_fin - 5*h_hom)
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bit>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace clean_chess;

int main() {
    std::ifstream in("/Users/computer/checkmate-work/tracks/t54_qc_t33/counterexample_thm2_1_W77_R103.uci");
    if (!in) { std::cerr << "FATAL: cannot open counterexample UCI\n"; return 1; }
    std::string start_fen;
    std::getline(in, start_fen);
    std::vector<std::string> ucis;
    std::string line;
    while (std::getline(in, line)) if (!line.empty()) ucis.push_back(line);

    Position pos = Position::from_fen(start_fen);
    if (!pos.is_valid() || pos.in_check() || pos.piece_count() != 32) {
        std::cerr << "FATAL: invalid start\n"; return 1;
    }
    // Verify exact 32-man standard army + opposite-colored bishops + all 16 pawns on ranks 2 & 7
    if (pos.pieces(WHITE, PAWN) != BB_RANK_2 || pos.pieces(BLACK, PAWN) != BB_RANK_7) {
        std::cerr << "FATAL: pawns not all on home ranks\n"; return 1;
    }
    for (Color c : {WHITE, BLACK}) {
        uint64_t b = pos.pieces(c, BISHOP);
        if (std::popcount(b) != 2 || !(b & BB_LIGHT_SQUARES) || !(b & BB_DARK_SQUARES)) {
            std::cerr << "FATAL: bad bishops\n"; return 1;
        }
    }

    std::unordered_map<StateKey, int, StateKeyHash> rep;
    int W = 0, C = 0, peak_rep = 0;
    for (size_t i = 0; i < ucis.size(); ++i) {
        if (!pos.is_valid() || pos.is_checkmate() || pos.is_stalemate() ||
            pos.is_seventyfive_moves() || pos.is_insufficient_material() || pos.halfmove_clock > 149) {
            std::cerr << "FATAL pre-ply " << (i + 1) << "\n"; return 1;
        }
        int rc = ++rep[pos.state_key()];
        peak_rep = std::max(peak_rep, rc);
        if (rc >= 5) { std::cerr << "FATAL 5-fold\n"; return 1; }
        Move mv = Move::from_uci(ucis[i]);
        if (!pos.is_legal(mv)) { std::cerr << "FATAL illegal " << ucis[i] << "\n"; return 1; }
        if (pos.is_capture(mv)) C++;
        else if (pos.piece_type_at(mv.from) == PAWN) W++;
        pos = pos.make_move_unchecked(mv);
    }
    if (!pos.is_valid() || !pos.is_checkmate()) {
        std::cerr << "FATAL not checkmate\n"; return 1;
    }
    int m = pos.piece_count();
    int p_fin = std::popcount(pos.pieces(PAWN));
    int h_hom = std::popcount(pos.pieces(WHITE, PAWN) & BB_RANK_2) +
                std::popcount(pos.pieces(BLACK, PAWN) & BB_RANK_7);
    int R = W + C;
    if (m != 6 || p_fin != 2 || h_hom != 2 || W != 77 || C != 26 || R != 103) {
        std::cerr << "FATAL unexpected counts\n"; return 1;
    }
    std::cout << "[PASS] Clean-Room C++20 Counterexample Verified!\n";
    std::cout << "       plies=" << ucis.size() << " | peak_rep=" << peak_rep
              << " | m=" << m << " p_fin=" << p_fin << " h_hom=" << h_hom
              << " | W=" << W << " (>76!) C=" << C << " R=" << R << " (>102!)\n";
    std::cout << "       final_fen=" << pos.fen() << "\n";
    return 0;
}
