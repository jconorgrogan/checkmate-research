// SA-54 Cold Adversarial Audit 1 (Clean-Room C++20 via clean_chess.hpp)
// Independently replays sequence_nofile_16498.uci AND Impossible-History-NoFile-16498.pgn
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <bit>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace clean_chess;

static int count_pieces(const Position& p, Color c, PieceType pt) {
    return std::popcount(p.pieces(c, pt));
}

int main() {
    const std::string uci_path = "/Users/computer/checkmate-work/tracks/t33_exact_depth/sequence_nofile_16498.uci";
    const std::string pgn_path = "/Users/computer/checkmate-work/tracks/t33_exact_depth/Impossible-History-NoFile-16498.pgn";

    std::ifstream in(uci_path);
    if (!in) { std::cerr << "FATAL: cannot open UCI\n"; return 1; }
    std::string start_fen;
    std::getline(in, start_fen);
    std::vector<std::string> ucis;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) ucis.push_back(line);
    }
    if (ucis.size() != 16498) {
        std::cerr << "FATAL: expected 16498 moves, got " << ucis.size() << "\n";
        return 1;
    }

    Position pos = Position::from_fen(start_fen);
    if (!pos.is_valid() || pos.in_check() || pos.turn != BLACK ||
        pos.castling != CR_NONE || pos.ep_square != NO_SQ ||
        pos.halfmove_clock != 0 || pos.fullmove_number != 1) {
        std::cerr << "FATAL: invalid start position\n";
        return 1;
    }
    if (pos.piece_count() != 32) {
        std::cerr << "FATAL: start piece count != 32\n";
        return 1;
    }
    if ((pos.pieces(PAWN) & (BB_RANK_1 | BB_RANK_8)) != 0) {
        std::cerr << "FATAL: start pawn on rank 1 or 8\n";
        return 1;
    }
    // Check exact standard 32-piece army + opposite-colored bishops for BOTH colors
    for (Color c : {WHITE, BLACK}) {
        if (count_pieces(pos, c, KING) != 1 ||
            count_pieces(pos, c, QUEEN) != 1 ||
            count_pieces(pos, c, ROOK) != 2 ||
            count_pieces(pos, c, BISHOP) != 2 ||
            count_pieces(pos, c, KNIGHT) != 2 ||
            count_pieces(pos, c, PAWN) != 8) {
            std::cerr << "FATAL: non-standard piece counts for color " << int(c) << "\n";
            return 1;
        }
        uint64_t bbb = pos.pieces(c, BISHOP);
        if ((bbb & BB_LIGHT_SQUARES) == 0 || (bbb & BB_DARK_SQUARES) == 0) {
            std::cerr << "FATAL: same-colored bishops for color " << int(c) << "\n";
            return 1;
        }
    }

    std::unordered_map<StateKey, int, StateKeyHash> rep;
    std::unordered_map<StateKey, int, StateKeyHash> first_seen;
    int cyc_a = -1, cyc_b = -1;
    int peak_rep = 0, resets = 0, noncap = 0, caps = 0, pawn_caps = 0;
    int promos = 0, ep_cnt = 0, cas_cnt = 0, dbl_cnt = 0;
    int switches = 0, last_t = -1, max_pre_clk = 0;
    std::map<int, int> gaps;

    for (size_t i = 0; i < ucis.size(); ++i) {
        int ply = int(i) + 1;
        if (!pos.is_valid() || pos.is_checkmate() || pos.is_stalemate() ||
            pos.is_insufficient_material() || pos.is_seventyfive_moves() ||
            pos.halfmove_clock > 149) {
            std::cerr << "FATAL pre-ply " << ply << " clk=" << pos.halfmove_clock << "\n";
            return 1;
        }
        max_pre_clk = std::max(max_pre_clk, int(pos.halfmove_clock));
        StateKey sk = pos.state_key();
        if (cyc_a == -1 && first_seen.count(sk)) {
            cyc_a = first_seen[sk];
            cyc_b = int(i);
        }
        first_seen.emplace(sk, int(i));
        int rc = ++rep[sk];
        peak_rep = std::max(peak_rep, rc);
        if (rc >= 5) {
            std::cerr << "FATAL 5-fold rep at ply " << ply << "\n";
            return 1;
        }

        Move mv = Move::from_uci(ucis[i]);
        if (!pos.is_legal(mv)) {
            std::cerr << "FATAL illegal move " << ucis[i] << " at ply " << ply << "\n";
            return 1;
        }
        PieceType pt = pos.piece_type_at(mv.from);
        bool is_cap = pos.is_capture(mv);
        bool is_ep = pos.is_en_passant(mv);
        bool is_cas = pos.is_castling(mv);
        if (pt == PAWN && (mv.to - mv.from == 16 || mv.from - mv.to == 16)) dbl_cnt++;
        if (is_ep) ep_cnt++;
        if (is_cas) cas_cnt++;
        if (mv.promo != NONE) promos++;
        if (pt == PAWN || is_cap) {
            resets++;
            gaps[pos.halfmove_clock]++;
            if (last_t != -1 && last_t != int(pos.turn)) switches++;
            last_t = int(pos.turn);
            if (is_cap) {
                caps++;
                if (pt == PAWN) pawn_caps++;
            } else {
                noncap++;
            }
        }
        pos = pos.make_move_unchecked(mv);
    }

    int rcf = ++rep[pos.state_key()];
    peak_rep = std::max(peak_rep, rcf);
    if (!pos.is_valid() || !pos.is_checkmate() || pos.turn != BLACK ||
        pos.is_seventyfive_moves() || pos.is_insufficient_material() ||
        pos.halfmove_clock != 150 || pos.fullmove_number != 8250 ||
        pos.piece_count() != 5 ||
        pos.fen() != "b6k/1p3KQ1/8/8/8/8/8/8 b - - 150 8250") {
        std::cerr << "FATAL final check failed: " << pos.fen() << "\n";
        return 1;
    }

    // Also parse and replay PGN using clean_chess::parse_pgn_file + Position::parse_san!
    auto games = parse_pgn_file(pgn_path);
    if (games.size() != 1) {
        std::cerr << "FATAL: expected 1 PGN game, got " << games.size() << "\n";
        return 1;
    }
    const auto& gm = games[0];
    auto fen_it = gm.headers.find("FEN");
    if (fen_it == gm.headers.end() || fen_it->second != start_fen) {
        std::cerr << "FATAL: PGN FEN header mismatch\n";
        return 1;
    }
    if (gm.san_moves.size() != ucis.size()) {
        std::cerr << "FATAL: PGN move count " << gm.san_moves.size() << " != " << ucis.size() << "\n";
        return 1;
    }
    Position ppos = Position::from_fen(start_fen);
    for (size_t i = 0; i < gm.san_moves.size(); ++i) {
        Move pmv = ppos.parse_san(gm.san_moves[i]);
        if (pmv.to_uci() != ucis[i]) {
            std::cerr << "FATAL: PGN move mismatch at ply " << (i + 1) << ": "
                      << pmv.to_uci() << " vs " << ucis[i] << "\n";
            return 1;
        }
        if (!ppos.is_legal(pmv)) {
            std::cerr << "FATAL: PGN move illegal at ply " << (i + 1) << "\n";
            return 1;
        }
        ppos = ppos.make_move_unchecked(pmv);
    }
    if (ppos.fen() != pos.fen()) {
        std::cerr << "FATAL: PGN end FEN mismatch\n";
        return 1;
    }

    std::cout << "[PASS] Clean-Room C++20 16,498-ply UCI + PGN audit PASS!\n";
    std::cout << "       plies=" << ucis.size()
              << " | resets=" << resets << " (W=" << noncap << ", C=" << caps
              << ", pawn_caps=" << pawn_caps << ", promos=" << promos
              << ", ep=" << ep_cnt << ", cas=" << cas_cnt << ", dbl=" << dbl_cnt << ")\n";
    std::cout << "       switches=" << switches << " | max_pre_clk=" << max_pre_clk
              << " | final_clk=" << pos.halfmove_clock << " | peak_rep=" << peak_rep
              << " | cycle=(" << cyc_a << ", " << cyc_b << ")\n";
    std::cout << "       gaps:";
    for (auto [g, c] : gaps) std::cout << " {" << g << ":" << c << "}";
    std::cout << "\n       final_fen=" << pos.fen() << "\n";
    std::cout << "       PGN SAN clean-room replay: " << gm.san_moves.size() << " moves exact match!\n";
    return 0;
}
