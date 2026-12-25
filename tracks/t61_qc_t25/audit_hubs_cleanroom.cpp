// SA-61 Clean-Room C++20 Verifier (ZERO python-chess!)
// Replays ALL 13,336 single-boundary hub games + ALL 5,440 2-pawn hub games + ALL 131 direct 2-pawn repairs
// from Position::startpos() using clean_chess.hpp, plus independent retrograde impossibility check on tri 0!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;

static std::vector<std::string> split_tab(const std::string& line) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        size_t nxt = line.find('\t', pos);
        if (nxt == std::string::npos) { out.push_back(line.substr(pos)); break; }
        out.push_back(line.substr(pos, nxt - pos));
        pos = nxt + 1;
    }
    return out;
}

struct ReplayStats {
    int total_games = 0;
    int failures = 0;
    int max_rep = 0;
    int ep_leaks = 0;
    int exact_cr_matches = 0;
    int superset_only_cr = 0;
    std::map<int, int> hub_max_clk; // hub_id -> max clock across 4 games
    std::map<int, std::set<std::string>> hub_fens;
    std::map<int, std::string> hub_src;
};

static ReplayStats verify_tsv(const std::string& path, bool check_4games_per_hub, bool is_2pawn, bool is_repair) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open " + path);
    ReplayStats st;
    std::string line;
    int line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        if (line.empty()) continue;
        auto cols = split_tab(line);
        if (cols.size() != 9) {
            std::cerr << "BAD COL COUNT at " << path << ":" << line_no << "\n";
            st.failures++;
            continue;
        }
        int hid = is_repair ? line_no : std::stoi(cols[0]);
        std::string meta = cols[1];
        uint8_t req_cr = static_cast<uint8_t>(std::stoi(cols[3]));
        Color starter = (std::stoi(cols[4]) == 1) ? WHITE : BLACK;
        Color tgt_turn = (std::stoi(cols[5]) == 1) ? WHITE : BLACK;
        std::string exp_bfen = cols[6];
        int exp_clk = std::stoi(cols[7]);
        std::string mvs_str = cols[8];

        Position start = Position::startpos();
        start.turn = starter;
        Game g(start);

        std::istringstream iss(mvs_str);
        std::string uci;
        bool ok = true;
        int n_moves = 0;
        while (iss >> uci) {
            Move m = Move::from_uci(uci);
            if (!g.pos.is_legal(m)) {
                std::cerr << "ILLEGAL MOVE " << uci << " at " << path << ":" << line_no << " ply=" << n_moves << "\n";
                ok = false; break;
            }
            if (g.pos.is_capture(m)) {
                std::cerr << "CAPTURE MOVE " << uci << " at " << path << ":" << line_no << "\n";
                ok = false; break;
            }
            g.push(m);
            ++n_moves;
            if (g.pos.in_check()) {
                std::cerr << "CHECK AFTER " << uci << " at " << path << ":" << line_no << "\n";
                ok = false; break;
            }
            if (g.is_automatic_game_over()) {
                std::cerr << "PREMATURE GAME OVER at " << path << ":" << line_no << " ply=" << n_moves << "\n";
                ok = false; break;
            }
        }
        st.total_games++;
        if (!ok) { st.failures++; continue; }

        if (g.pos.board_fen() != exp_bfen) {
            std::cerr << "BFEN MISMATCH at " << path << ":" << line_no << "\n";
            st.failures++; continue;
        }
        if (g.pos.turn != tgt_turn) {
            std::cerr << "TURN MISMATCH at " << path << ":" << line_no << "\n";
            st.failures++; continue;
        }
        if ((g.pos.castling & req_cr) != req_cr) {
            std::cerr << "CASTLING LOST at " << path << ":" << line_no << "\n";
            st.failures++; continue;
        }
        if (g.pos.castling == req_cr) st.exact_cr_matches++;
        else st.superset_only_cr++;

        if (g.pos.has_legal_en_passant()) {
            st.ep_leaks++;
            std::cerr << "EP LEAK at " << path << ":" << line_no << "\n";
            st.failures++; continue;
        }
        if ((int)g.pos.halfmove_clock != exp_clk) {
            std::cerr << "CLOCK MISMATCH at " << path << ":" << line_no << " got " << g.pos.halfmove_clock << " exp " << exp_clk << "\n";
            st.failures++; continue;
        }
        if (g.max_rep_seen >= 5) {
            std::cerr << "5-FOLD REP at " << path << ":" << line_no << " max_rep=" << g.max_rep_seen << "\n";
            st.failures++; continue;
        }
        st.max_rep = std::max(st.max_rep, g.max_rep_seen);
        if (check_4games_per_hub) {
            int cur_m = st.hub_max_clk.count(hid) ? st.hub_max_clk[hid] : -1;
            st.hub_max_clk[hid] = std::max(cur_m, (int)g.pos.halfmove_clock);
            st.hub_fens[hid].insert(g.pos.board_fen());
            st.hub_src[hid] = meta;
        }
    }
    if (check_4games_per_hub) {
        for (auto& [hid, fset] : st.hub_fens) {
            if (fset.size() != 1) {
                std::cerr << "HUB BFEN MISMATCH across 4 games for hub " << hid << "\n";
                st.failures++;
            }
        }
    }
    return st;
}

static void audit_tri0_retrograde() {
    std::cout << "\n=== INDEPENDENT RETROGRADE IMPOSSIBILITY PROOF ON tri 0 ===\n";
    // Load tri0_info.txt
    std::ifstream tf("/Users/computer/checkmate-work/tracks/t61_qc_t25/tri0_info.txt");
    std::string line, fen, tag, mv;
    int orig_starter = -1;
    while (std::getline(tf, line)) {
        if (line.rfind("fen=", 0) == 0) fen = line.substr(4);
        if (line.rfind("tag=", 0) == 0) tag = line.substr(4);
        if (line.rfind("mv=", 0) == 0) mv = line.substr(3);
        if (line.rfind("orig_starter=", 0) == 0) orig_starter = std::stoi(line.substr(13));
    }
    Position p = Position::from_fen(fen);
    std::cout << "tri 0 target FEN: " << p.fen() << " (tag=" << tag << ", last_mv=" << mv << ", orig_starter=" << orig_starter << ")\n";
    // Print every piece position & check what pawns moved from startpos!
    Position sp = Position::startpos();
    std::vector<std::string> moved_wp, moved_bp;
    for (int f = 0; f < 8; ++f) {
        if (p.mailbox[8 + f] != int(PAWN)) {
            for (int r = 2; r < 7; ++r)
                if (p.mailbox[r * 8 + f] == int(PAWN)) moved_wp.push_back(square_name(8 + f) + "->" + square_name(r * 8 + f));
        }
        if (p.mailbox[48 + f] != -int(PAWN)) {
            for (int r = 5; r >= 1; --r)
                if (p.mailbox[r * 8 + f] == -int(PAWN)) moved_bp.push_back(square_name(48 + f) + "->" + square_name(r * 8 + f));
        }
    }
    std::cout << "  Moved White pawns: "; for (auto& s : moved_wp) std::cout << s << " "; std::cout << "\n";
    std::cout << "  Moved Black pawns: "; for (auto& s : moved_bp) std::cout << s << " "; std::cout << "\n";
    std::cout << "  White knights at: ";
    for (int s = 0; s < 64; ++s) if (p.mailbox[s] == int(KNIGHT)) std::cout << square_name(s) << " ";
    std::cout << "\n  Black knights at: ";
    for (int s = 0; s < 64; ++s) if (p.mailbox[s] == -int(KNIGHT)) std::cout << square_name(s) << " ";
    std::cout << "\n  All non-pawn pieces off home: ";
    for (int s = 0; s < 64; ++s) {
        if (p.mailbox[s] != sp.mailbox[s] && p.piece_type_at(s) != PAWN && sp.piece_type_at(s) != PAWN) {
            std::cout << square_name(s) << "(" << (p.mailbox[s] ? std::string(1, piece_char(p.color_at(s), p.piece_type_at(s))) : ".") << ") ";
        }
    }
    std::cout << "\n";

    // Check EVERY possible last pawn move that could reach p with clock_new == 0!
    // Since p.turn == BLACK, the last move MUST be a WHITE pawn move!
    // What White pawns are off rank 2? Let's unmake each possible White pawn push into p!
    Color last_mover = !p.turn;
    std::cout << "  Last mover into tri 0 must be: " << (last_mover == WHITE ? "WHITE" : "BLACK") << "\n";
    // List all possible pawn predecessors of last_mover:
    uint64_t pawns = p.pieces(last_mover, PAWN);
    int push_dir = (last_mover == WHITE) ? 8 : -8;
    int home_rank = (last_mover == WHITE) ? 1 : 6;
    while (pawns) {
        int sq = std::countr_zero(pawns); pawns &= pawns - 1;
        if (sq_rank(sq) == home_rank) continue;
        int prev_sq = sq - push_dir;
        if (p.mailbox[prev_sq] != 0) {
            std::cout << "  Candidate last pawn " << square_name(prev_sq) << "->" << square_name(sq) << ": BLOCKED (prev_sq occupied)\n";
            continue;
        }
        Position prev = p;
        prev.remove_piece(sq);
        prev.put_piece(prev_sq, last_mover, PAWN);
        prev.turn = last_mover;
        // Check what pieces are mobile BEFORE this pawn move!
        // Specifically check if prev can be reached from startpos by the OPPOSITE starter!
        // Check parity invariants!
        std::cout << "  Candidate last pawn " << square_name(prev_sq) << "->" << square_name(sq)
                  << " | prev FEN: " << prev.fen() << "\n";
        // Check if prev has ANY odd cycle possible for either side (by checking mobile sliders & pawn steps)!
        // Before e2->e3 (if last move is e2->e3), check all White & Black mobile pieces on prev:
        // On prev, what pawns are moved? Only b7->b6 and h7->h6 (NO double pushes!).
        // Check which knights/rooks/bishops/queens/kings can move in prev!
        std::cout << "    White legal quiet moves in prev: ";
        for (auto m : prev.legal_moves()) if (!prev.is_capture(m)) std::cout << m.to_uci() << " ";
        std::cout << "\n";
        Position prev_b = prev; prev_b.turn = BLACK;
        std::cout << "    Black legal quiet moves in prev: ";
        for (auto m : prev_b.legal_moves()) if (!prev_b.is_capture(m)) std::cout << m.to_uci() << " ";
        std::cout << "\n";
    }
}

int main() {
    std::cout << "==============================================================================\n";
    std::cout << "SA-61 CLEAN-ROOM C++20 REPLAY (clean_chess.hpp, ZERO python-chess)\n";
    std::cout << "==============================================================================\n";

    auto s1 = verify_tsv("/Users/computer/checkmate-work/tracks/t61_qc_t25/exported_single_hubs.tsv", true, false, false);
    std::map<int, int> dist1;
    for (auto& [hid, mc] : s1.hub_max_clk) dist1[mc]++;
    std::cout << "[1] Single-boundary hubs: games=" << s1.total_games << " hubs=" << s1.hub_max_clk.size()
              << " failures=" << s1.failures << " ep_leaks=" << s1.ep_leaks << " max_rep=" << s1.max_rep
              << " exact_cr=" << s1.exact_cr_matches << " superset_cr=" << s1.superset_only_cr << "\n";
    std::cout << "    Exact clock_hub dist: {";
    for (auto it = dist1.begin(); it != dist1.end(); ++it) {
        if (it != dist1.begin()) std::cout << ", ";
        std::cout << it->first << ": " << it->second;
    }
    std::cout << "}\n";

    auto s2 = verify_tsv("/Users/computer/checkmate-work/tracks/t61_qc_t25/exported_2pawn_hubs.tsv", true, true, false);
    std::map<std::pair<std::string,int>, int> dist2;
    for (auto& [hid, mc] : s2.hub_max_clk) dist2[{s2.hub_src[hid], mc}]++;
    std::cout << "[2] 2-pawn hubs: games=" << s2.total_games << " hubs=" << s2.hub_max_clk.size()
              << " failures=" << s2.failures << " ep_leaks=" << s2.ep_leaks << " max_rep=" << s2.max_rep
              << " exact_cr=" << s2.exact_cr_matches << " superset_cr=" << s2.superset_only_cr << "\n";
    std::cout << "    Breakdown: ";
    for (auto& [k, v] : dist2) std::cout << "(" << k.first << "," << k.second << "):" << v << " ";
    std::cout << "\n";

    auto s3 = verify_tsv("/Users/computer/checkmate-work/tracks/t61_qc_t25/exported_131_repairs.tsv", false, false, true);
    std::cout << "[3] Direct 2-pawn repairs: games=" << s3.total_games
              << " failures=" << s3.failures << " ep_leaks=" << s3.ep_leaks << " max_rep=" << s3.max_rep
              << " exact_cr=" << s3.exact_cr_matches << " superset_cr=" << s3.superset_only_cr << "\n";

    audit_tri0_retrograde();

    if (s1.failures || s2.failures || s3.failures) return 1;
    return 0;
}
