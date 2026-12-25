// verify_bottom32.cpp — Clean-room verification of the bottom-of-tower 32-piece
// Checkmate-Starting-Order/certificates.csv (56 opening paths + all exception paths)
// using ONLY clean_chess.hpp (ZERO python-chess!).

#include "clean_chess.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace clean_chess;

static const std::string DIR =
    "/Users/computer/checkmate-work/extracted/Knight-Defense/prior/Checkmate-32-Proof/Checkmate-Starting-Order";

static int g_pass = 0, g_fail = 0;
static void check(bool c, const std::string& m) {
    if (c) ++g_pass; else { ++g_fail; std::cerr << "[FAIL] " << m << "\n"; }
}
static std::string trim_cr(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}
static std::vector<std::string> split_ws(const std::string& s) {
    std::istringstream iss(s);
    std::vector<std::string> out; std::string w;
    while (iss >> w) out.push_back(std::move(w));
    return out;
}
static std::vector<std::string> split_csv(const std::string& s) {
    std::vector<std::string> out; std::string cur;
    for (char ch : s) {
        if (ch == ',') { out.push_back(std::move(cur)); cur.clear(); }
        else cur.push_back(ch);
    }
    out.push_back(std::move(cur));
    return out;
}

static Position replay_quiet(int t, const std::vector<std::string>& line, const Position* goal) {
    Game g(Position::startpos());
    for (const auto& u : line) {
        Move k = Move::from_uci(u);
        if (t == 0) k = k.mirror();
        check(g.pos.is_legal(k) && !g.pos.is_capture(k) && !g.pos.is_castling(k), "bottom32 quiet legal");
        check(!g.is_automatic_game_over(), "bottom32 FIDE non-over");
        g.push(k);
        check(g.pos.halfmove_clock < 150, "bottom32 clock < 150");
    }
    if (goal) {
        Position target = (t == 1) ? *goal : goal->mirror();
        check(g.pos.board_fen() == target.board_fen() && g.pos.turn == target.turn, "bottom32 target match");
    }
    return g.pos;
}

static Position decode_pos(int z, int m, uint64_t u, uint64_t v) {
    Position b = Position::startpos();
    for (int s : {B1, G1, B8, G8}) b.remove_piece(s);
    static constexpr int H[4] = {A8, H8, A1, H1};
    int p5 = 1;
    for (int j = 0; j < 4; ++j) {
        int r = (m / p5) % 5; p5 *= 5;
        Color c = (j < 2) ? BLACK : WHITE;
        if (r >= 2) { b.remove_piece(H[j] ^ 8); b.put_piece(H[j] ^ 16, c, PAWN); }
        if (r == 4) { b.remove_piece(H[j]); b.put_piece(H[j] ^ 8, c, ROOK); }
        if (r == 1 || r == 3) { b.remove_piece(H[j]); b.put_piece(H[j] ^ 1, c, ROOK); }
    }
    int p = 48 + (z % 8);
    if (b.piece_type_at(p) != PAWN) p -= 8;
    b.remove_piece(p); b.put_piece(z, BLACK, PAWN);
    while (u) { int s = std::countr_zero(u); u &= u - 1; check(!b.has_piece(s), "empty u"); b.put_piece(s, BLACK, KNIGHT); }
    while (v) { int s = std::countr_zero(v); v &= v - 1; check(!b.has_piece(s), "empty v"); b.put_piece(s, WHITE, KNIGHT); }
    check(b.piece_count() == 32, "32 pieces");
    return b;
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::ifstream in(DIR + "/expected.log");
    std::string line;
    std::getline(in, line);
    check(trim_cr(line) == "pre 350460810 26", "pre 350460810 26");

    std::set<std::tuple<int, int, uint64_t, uint64_t>> needed;
    long long total_targets = 0;
    int opening_paths = 0;
    while (std::getline(in, line)) {
        auto toks = split_ws(trim_cr(line));
        if (toks.empty()) continue;
        int z = std::stoi(toks[0]), depth = std::stoi(toks[3]), miss = std::stoi(toks[5]);
        long long targets = std::stoll(toks[4]);
        check(depth <= 28, "depth <= 28");
        total_targets += targets;

        // Verify 4 opening paths for z
        std::string p = square_name(48 + (z % 8)), a = square_name(z);
        std::vector<std::string> sh = {p + a}, lg;
        if (z < 40) {
            std::string x = square_name(z + 8);
            lg = {p + x, x + a};
        } else if (z == 45) {
            lg = {p + a, "e8f7", "f7e6", "e6d6", "d6d5", "d5e6", "e6f7", "f7e8"};
        } else {
            static const std::map<int, std::pair<std::string, std::string>> mp = {
                {41, {"c8", "a6"}}, {42, {"d8", "b6"}}, {43, {"c8", "e6"}},
                {44, {"f8", "d6"}}, {46, {"f8", "h6"}}
            };
            auto [h, tt] = mp.at(z);
            lg = {p + a, h + p, p + tt, tt + h};
        }
        for (int first : {0, 1}) {
            for (int turn : {0, 1}) {
                const auto& upper = (first != turn) ? sh : lg;
                int n = static_cast<int>(upper.size()) + first - turn;
                std::vector<std::string> lower;
                for (int k = 0; k < n / 2; ++k) { lower.push_back("b1a3"); lower.push_back("a3b1"); }
                std::vector<std::string> seq;
                for (size_t i = 0; i < lower.size() + upper.size(); ++i) {
                    seq.push_back(((int(i) % 2) == first ? upper : lower)[i / 2]);
                }
                Position goal = Position::startpos();
                goal.remove_piece(48 + (z % 8));
                goal.put_piece(z, BLACK, PAWN);
                goal.turn = (turn == 1) ? WHITE : BLACK;
                Position res = replay_quiet(first, seq, &goal);
                check(res.halfmove_clock <= 15, "opening path clock <= 15");
                ++opening_paths;
            }
        }

        std::ifstream fin(DIR + "/full/" + std::to_string(z));
        std::string fl;
        int fcnt = 0;
        while (std::getline(fin, fl)) {
            auto ft = split_ws(trim_cr(fl));
            if (ft.empty()) continue;
            needed.emplace(z, std::stoi(ft[0]), std::stoull(ft[1]), std::stoull(ft[2]));
            ++fcnt;
        }
        check(fcnt == miss, "full/z miss count matches expected.log");
    }

    int exc_count = static_cast<int>(needed.size());
    int exc_games = 0, top_clock = 0;
    {
        std::ifstream cinf(DIR + "/certificates.csv");
        std::string ln;
        std::getline(cinf, ln); // header
        while (std::getline(cinf, ln)) {
            ln = trim_cr(ln);
            if (ln.empty()) continue;
            auto r = split_csv(ln);
            int z = std::stoi(r[0]), m = std::stoi(r[1]);
            uint64_t u = std::stoull(r[2]), v = std::stoull(r[3]);
            auto key = std::make_tuple(z, m, u, v);
            check(needed.erase(key) == 1, "certificate key in needed");
            Position goal = decode_pos(z, m, u, v);
            for (int t : {0, 1}) {
                auto seq = split_ws(r[4 + t]);
                check(seq.size() <= 44, "cert len <= 44");
                Position res = replay_quiet(t, seq, &goal);
                top_clock = std::max<int>(top_clock, res.halfmove_clock);
                ++exc_games;
            }
        }
    }
    check(needed.empty() && top_clock <= 14, "All exception certificates covered, max clock <= 14");

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "=== BOTTOM-OF-TOWER (Checkmate-Starting-Order) CLEAN-ROOM VERIFICATION ===\n"
              << "Opening paths replayed:   " << opening_paths << "\n"
              << "Exception keys / games:   " << exc_count << " / " << exc_games << "\n"
              << "Max end clock:            " << top_clock << "\n"
              << "Normalized pawn targets:  " << total_targets << "\n"
              << "Assertions Passed: " << g_pass << "  Failed: " << g_fail
              << "  Elapsed: " << std::fixed << std::setprecision(3) << sec << " s\n";
    return g_fail == 0 ? 0 : 1;
}
