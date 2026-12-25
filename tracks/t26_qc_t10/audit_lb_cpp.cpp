// SA-26 Cold Adversarial Clean-Room C++20 Verifier for sequence_new.uci
// Uses SA-20's independent zero-dependency engine clean_chess.hpp
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <unordered_map>

using namespace clean_chess;

int main() {
    std::ifstream in("/Users/computer/checkmate-work/tracks/t10_depth_and_6p/sequence_new.uci");
    if (!in) {
        std::cerr << "FATAL: cannot open sequence_new.uci\n";
        return 1;
    }

    std::string start_fen;
    std::getline(in, start_fen);
    std::vector<std::string> uci_moves;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            std::cerr << "FATAL: empty line in sequence_new.uci\n";
            return 1;
        }
        uci_moves.push_back(line);
    }

    Position pos = Position::from_fen(start_fen);
    if (!pos.is_valid()) {
        std::cerr << "FATAL: invalid start position\n";
        return 1;
    }
    if (pos.turn != WHITE || pos.castling != CR_NONE || pos.ep_square != NO_SQ ||
        pos.halfmove_clock != 0 || pos.fullmove_number != 1) {
        std::cerr << "FATAL: unexpected start metadata\n";
        return 1;
    }
    if (pos.in_check(WHITE) || pos.in_check(BLACK)) {
        std::cerr << "FATAL: king in check at start\n";
        return 1;
    }
    if (std::popcount(pos.occ_all) != 32) {
        std::cerr << "FATAL: start piece count != 32\n";
        return 1;
    }
    // Check standard 32-piece material + opposite-colored bishops
    for (Color c : {WHITE, BLACK}) {
        if (std::popcount(pos.bb[c][KING - 1]) != 1 ||
            std::popcount(pos.bb[c][QUEEN - 1]) != 1 ||
            std::popcount(pos.bb[c][ROOK - 1]) != 2 ||
            std::popcount(pos.bb[c][KNIGHT - 1]) != 2 ||
            std::popcount(pos.bb[c][BISHOP - 1]) != 2 ||
            std::popcount(pos.bb[c][PAWN - 1]) != 8) {
            std::cerr << "FATAL: non-standard start material\n";
            return 1;
        }
        uint64_t b = pos.bb[c][BISHOP - 1];
        if (!(b & BB_LIGHT_SQUARES) || !(b & BB_DARK_SQUARES)) {
            std::cerr << "FATAL: same-colored bishops at start\n";
            return 1;
        }
        uint64_t home = (c == WHITE) ? BB_RANK_2 : BB_RANK_7;
        if (pos.bb[c][PAWN - 1] != home) {
            std::cerr << "FATAL: pawns not on home rank at start\n";
            return 1;
        }
    }

    std::unordered_map<StateKey, int, StateKeyHash> rep_counts;
    std::unordered_map<StateKey, int, StateKeyHash> first_ply;
    int cycle_a = -1, cycle_b = -1;
    int peak_rep = 0;
    int resets = 0, noncap_pawn = 0, caps = 0, pawn_caps = 0, promos = 0, switches = 0;
    int last_reset_turn = -1;
    int men32_plies = 0;
    int max_clock_pre = 0;
    std::map<int, int> gap_hist;

    for (size_t i = 0; i < uci_moves.size(); ++i) {
        int ply = static_cast<int>(i) + 1;
        if (!pos.is_valid()) {
            std::cerr << "FATAL: invalid position before ply " << ply << "\n";
            return 1;
        }
        if (pos.is_checkmate() || pos.is_stalemate() || pos.is_insufficient_material() ||
            pos.is_seventyfive_moves()) {
            std::cerr << "FATAL: premature terminal/draw before ply " << ply << "\n";
            return 1;
        }
        if (pos.halfmove_clock >= 150) {
            std::cerr << "FATAL: halfmove_clock=" << pos.halfmove_clock << " before ply " << ply << "\n";
            return 1;
        }
        max_clock_pre = std::max(max_clock_pre, static_cast<int>(pos.halfmove_clock));

        // 32-man file condition
        if (std::popcount(pos.occ_all) == 32) {
            men32_plies++;
            for (Color c : {WHITE, BLACK}) {
                uint64_t p = pos.bb[c][PAWN - 1];
                int fmask = 0;
                while (p) {
                    int sq = std::countr_zero(p);
                    p &= p - 1;
                    fmask |= (1 << sq_file(sq));
                }
                if (fmask != 0xFF) {
                    std::cerr << "FATAL: 32-man file condition failed at ply " << ply << "\n";
                    return 1;
                }
            }
        }

        // Repetition check (strict FIDE effective EP)
        StateKey k = pos.state_key();
        if (first_ply.count(k) && cycle_a == -1) {
            cycle_a = first_ply[k];
            cycle_b = ply - 1;
        } else if (!first_ply.count(k)) {
            first_ply[k] = ply - 1;
        }
        int rc = ++rep_counts[k];
        peak_rep = std::max(peak_rep, rc);
        if (rc >= 5) {
            std::cerr << "FATAL: 5-fold repetition before ply " << ply << "\n";
            return 1;
        }

        // Legal move check
        Move mv = Move::from_uci(uci_moves[i]);
        if (mv.to_uci() != uci_moves[i]) {
            std::cerr << "FATAL: non-canonical UCI at ply " << ply << "\n";
            return 1;
        }
        if (!pos.is_legal(mv)) {
            std::cerr << "FATAL: ILLEGAL MOVE " << uci_moves[i] << " at ply " << ply
                      << " FEN: " << pos.fen() << "\n";
            return 1;
        }

        bool is_cap = pos.is_capture(mv);
        bool is_pawn = (pos.piece_type_at(mv.from) == PAWN);
        if (mv.promo != NONE) promos++;
        if (is_cap || is_pawn) {
            resets++;
            gap_hist[pos.halfmove_clock]++;
            if (last_reset_turn != -1 && last_reset_turn != static_cast<int>(pos.turn)) {
                switches++;
            }
            last_reset_turn = static_cast<int>(pos.turn);
            if (is_cap) {
                caps++;
                if (is_pawn) pawn_caps++;
            } else {
                noncap_pawn++;
            }
        }

        pos = pos.make_move_unchecked(mv);
    }

    // Final position checks
    StateKey kf = pos.state_key();
    int rcf = ++rep_counts[kf];
    peak_rep = std::max(peak_rep, rcf);
    if (rcf != 1) {
        std::cerr << "FATAL: final checkmate position repeated? count=" << rcf << "\n";
        return 1;
    }
    if (!pos.is_valid() || !pos.is_checkmate() || pos.turn != BLACK) {
        std::cerr << "FATAL: final position is not valid White checkmate\n";
        return 1;
    }
    if (pos.is_seventyfive_moves()) {
        std::cerr << "FATAL: clean_chess says 75-move draw at checkmate!\n";
        return 1;
    }
    if (pos.halfmove_clock != 150) {
        std::cerr << "FATAL: final clock=" << pos.halfmove_clock << " != 150\n";
        return 1;
    }
    if (std::popcount(pos.occ_all) != 5) {
        std::cerr << "FATAL: final piece count != 5\n";
        return 1;
    }
    if (pos.fen() != "b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8174") {
        std::cerr << "FATAL: final FEN mismatch: " << pos.fen() << "\n";
        return 1;
    }
    // Corner obstruction check
    if (pos.mailbox[A8] != -int(BISHOP) || pos.mailbox[B7] != -int(PAWN)) {
        std::cerr << "FATAL: corner obstruction missing\n";
        return 1;
    }

    std::cout << "CLEAN-ROOM C++20 AUDIT PASS!\n";
    std::cout << "  Plies: " << uci_moves.size() << " | Resets: " << resets
              << " (" << noncap_pawn << " non-cap pawn + " << caps << " caps; "
              << pawn_caps << " pawn caps, " << promos << " promos)\n";
    std::cout << "  Switches: " << switches << " | Gaps:";
    for (auto [g, c] : gap_hist) std::cout << " {" << g << ": " << c << "}";
    std::cout << "\n";
    std::cout << "  Max clock pre-move: " << max_clock_pre
              << " | Final clock: " << pos.halfmove_clock
              << " | Peak rep: " << peak_rep
              << " | 32-man plies: " << men32_plies << "\n";
    std::cout << "  First cycle: (" << cycle_a << ", " << cycle_b << ")\n";
    std::cout << "  Final FEN: " << pos.fen() << "\n";
    return 0;
}
