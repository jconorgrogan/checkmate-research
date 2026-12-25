// test_perft.cpp — Rigorous Perft & FIDE Edge-Case Calibration Suite for clean_chess.hpp
#include "clean_chess.hpp"

#include <chrono>
#include <iostream>
#include <vector>

using namespace clean_chess;

static int g_pass = 0, g_fail = 0;

static void check(bool cond, const std::string& msg) {
    if (cond) {
        ++g_pass;
    } else {
        ++g_fail;
        std::cerr << "[FAIL] " << msg << "\n";
    }
}

struct PerftCase {
    std::string name;
    std::string fen;
    std::vector<std::pair<int, uint64_t>> expected;
};

int main() {
    auto t0 = std::chrono::steady_clock::now();

    std::vector<PerftCase> suite = {
        {
            "Startpos (Standard Chess)",
            Position::START_FEN,
            {{1, 20}, {2, 400}, {3, 8902}, {4, 197281}, {5, 4865609}, {6, 119060324}}
        },
        {
            "Kiwipete (CPW Pos 2: Castling + EP + Promotions)",
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            {{1, 48}, {2, 2039}, {3, 97862}, {4, 4085603}, {5, 193690690}}
        },
        {
            "CPW Pos 3 (Horizontal EP Pin + Checks)",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
            {{1, 14}, {2, 191}, {3, 2812}, {4, 43238}, {5, 674624}, {6, 11030083}}
        },
        {
            "CPW Pos 4 (Promotions + Castling)",
            "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
            {{1, 6}, {2, 264}, {3, 9467}, {4, 422333}, {5, 15833292}}
        },
        {
            "CPW Pos 4 Mirrored",
            "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1",
            {{1, 6}, {2, 264}, {3, 9467}, {4, 422333}, {5, 15833292}}
        },
        {
            "CPW Pos 5 (Promotion + Check + Castling)",
            "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
            {{1, 44}, {2, 1486}, {3, 62379}, {4, 2103487}, {5, 89941194}}
        },
        {
            "CPW Pos 6 (Deep Tactical Symmetry)",
            "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
            {{1, 46}, {2, 2079}, {3, 89890}, {4, 3894594}, {5, 164075551}}
        },
        {
            "TalkChess EP Discovered Check Pin",
            "3k4/3p4/8/K1P4r/8/8/8/8 b - - 0 1",
            {{1, 18}, {2, 92}, {3, 1670}, {4, 10138}, {5, 185429}, {6, 1134888}}
        },
        {
            "Illegal EP Capture Pin (White to move)",
            "8/8/4k3/8/2p5/8/B2P2K1/8 w - - 0 1",
            {{1, 13}, {2, 102}, {3, 1266}, {4, 10276}, {5, 135655}}
        }
    };

    std::cout << "=== CLEAN-ROOM ENGINE PERFT CALIBRATION ===\n";
    uint64_t total_nodes = 0;
    for (const auto& tc : suite) {
        Position pos = Position::from_fen(tc.fen);
        std::cout << "\n[" << tc.name << "] FEN: " << tc.fen << "\n";
        for (auto [d, exp] : tc.expected) {
            auto s0 = std::chrono::steady_clock::now();
            uint64_t got = pos.perft(d);
            auto s1 = std::chrono::steady_clock::now();
            double ms = std::chrono::duration<double, std::milli>(s1 - s0).count();
            total_nodes += got;
            bool ok = (got == exp);
            check(ok, tc.name + " depth " + std::to_string(d) + ": got " + std::to_string(got) + " expected " + std::to_string(exp));
            std::cout << "  perft(" << d << ") = " << got << " (expected " << exp << ") "
                      << (ok ? "PASS" : "FAIL") << " [" << ms << " ms]\n";
        }
    }

    std::cout << "\n=== FIDE EDGE-CASE UNIT TESTS ===\n";
    // 1. Horizontal en passant pin (e4xd3 exposes king on a4 to rook on h4)
    {
        Position p = Position::from_fen("8/8/8/8/k2Pp2R/8/8/4K3 b - d3 0 1");
        check(!p.is_legal(Move::from_uci("e4d3")), "Horizontal EP pin must forbid e4d3");
        check(!p.has_legal_en_passant(), "Horizontal EP pin must make effective EP false");
        check(p.fen4(true) == "8/8/8/8/k2Pp2R/8/8/4K3 b - -", "fen4(legal_ep) omits illegal EP");
    }
    // 2. Diagonal en passant pin (e4xd3 exposes king on a8 to bishop on h1)
    {
        Position p = Position::from_fen("k7/8/8/8/3Pp3/8/8/4K2B b - d3 0 1");
        check(!p.is_legal(Move::from_uci("e4d3")), "Diagonal EP pin must forbid e4d3");
        check(!p.has_legal_en_passant(), "Diagonal EP pin must make effective EP false");
    }
    // 3. En passant resolving check from double-pushed pawn
    {
        Position p = Position::from_fen("8/8/8/2k5/3Pp3/8/8/4K3 b - d3 0 1");
        check(p.in_check(BLACK), "Black king in check from d4 pawn");
        check(p.is_legal(Move::from_uci("e4d3")), "EP capture must legally resolve pawn check");
        check(p.has_legal_en_passant(), "Effective EP must be true when EP resolves check");
    }
    // 4. Castling blocked by attack on e1, f1, g1, d1, c1, but NOT b1!
    {
        // Rook on b8 attacks b1 (white queenside castling MUST be legal since king doesn't cross b1!)
        Position p = Position::from_fen("1r2k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
        check(p.is_legal(Move::from_uci("e1c1")), "O-O-O legal when only b1 is attacked");
        check(p.is_legal(Move::from_uci("e1g1")), "O-O legal");
        // Rook on c8 attacks c1 -> O-O-O illegal
        Position p2 = Position::from_fen("2r1k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
        check(!p2.is_legal(Move::from_uci("e1c1")), "O-O-O illegal when c1 is attacked");
        // Rook on d8 attacks d1 -> O-O-O illegal
        Position p3 = Position::from_fen("3rk3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
        check(!p3.is_legal(Move::from_uci("e1c1")), "O-O-O illegal when d1 is attacked");
        // Rook on e8 attacks e1 -> both castles illegal
        Position p4 = Position::from_fen("4r1k1/8/8/8/8/8/8/R3K2R w KQ - 0 1");
        check(!p4.is_legal(Move::from_uci("e1c1")) && !p4.is_legal(Move::from_uci("e1g1")), "No castling out of check");
        // Capturing corner rook revokes opponent castling right
        Position p5 = Position::from_fen("r3k2r/8/8/8/8/8/1b6/R3K2R b KQkq - 0 1");
        Position p6 = p5.push_uci("b2a1");
        check(p6.castling_fen() == "Kkq", "Capturing a1 rook revokes White Q right");
    }
    // 5. 75-move rule & mate precedence
    {
        // White mates with Ra8# on halfmove_clock 149 -> 150! Mate MUST take precedence!
        Game g(Position::from_fen("6k1/5ppp/8/8/8/8/8/R3K3 w - - 149 80"));
        check(!g.is_automatic_game_over(), "Not game over at clock 149");
        g.push_uci("a1a8");
        check(g.pos.halfmove_clock == 150, "Clock reaches 150");
        check(g.pos.is_checkmate(), "Ra8# is checkmate");
        check(!g.pos.is_seventyfive_moves(), "Checkmate takes precedence over 75-move draw");
        check(g.outcome_string() == "1-0", "Outcome is 1-0 on 150th quiet ply checkmate");

        // Quiet non-mate move at clock 149 -> 150 triggers 75-move automatic draw
        Game g2(Position::from_fen("6k1/5ppp/8/8/8/8/8/R3K3 w - - 149 80"));
        g2.push_uci("a1a2");
        check(g2.pos.halfmove_clock == 150, "Clock reaches 150");
        check(g2.pos.is_seventyfive_moves(), "75-move automatic draw triggered");
        check(g2.is_automatic_game_over() && g2.outcome_string() == "1/2-1/2", "Outcome is 1/2-1/2");
    }
    // 6. 5-fold repetition + legal-EP repetition key distinction
    {
        Game g(Position::startpos());
        // Repeat startpos 4 more times (total 5 occurrences) via Nf3 Nf6 Ng1 Ng8
        for (int rep = 0; rep < 4; ++rep) {
            check(!g.is_automatic_game_over(), "Not 5-fold before 5th occurrence");
            g.push_uci("g1f3"); g.push_uci("g8f6"); g.push_uci("f3g1"); g.push_uci("f6g8");
        }
        check(g.current_repetition_count() == 5, "Startpos reached 5 times");
        check(g.is_fivefold_repetition() && g.is_automatic_game_over(), "5-fold automatic draw triggered");

        // Legal EP distinguishes first occurrence from subsequent occurrences
        Game gep(Position::from_fen("4k3/8/8/8/3p4/8/4P3/4K3 w - - 0 1"));
        gep.push_uci("e2e4"); // d4xe3 is LEGAL here -> effective_ep = e3!
        check(gep.pos.effective_ep_square() == E3, "Legal EP square e3");
        StateKey k1 = gep.pos.state_key();
        gep.push_uci("e8d7"); gep.push_uci("e1d1"); gep.push_uci("d7e8"); gep.push_uci("d1e1");
        // Same placement, same turn, but NO ep now!
        check(!(gep.pos.state_key() == k1), "Position with legal EP != position without legal EP");
        check(gep.pos.effective_ep_square() == NO_SQ, "Effective EP cleared after reply");
    }
    // 7. Insufficient material (FIDE dead positions)
    {
        check(Position::from_fen("4k3/8/8/8/8/8/8/4K3 w - - 0 1").is_insufficient_material(), "K vs K dead");
        check(Position::from_fen("4k3/8/8/8/8/8/8/4KN2 w - - 0 1").is_insufficient_material(), "KN vs K dead");
        check(Position::from_fen("4k3/8/8/8/8/8/8/4KB2 w - - 0 1").is_insufficient_material(), "KB vs K dead");
        check(Position::from_fen("4kb2/8/8/8/8/8/8/2B1K3 w - - 0 1").is_insufficient_material(), "KB(c1 dark) vs KB(f8 dark) dead");
        check(!Position::from_fen("4kb2/8/8/8/8/8/8/4KB2 w - - 0 1").is_insufficient_material(), "KB(f1 light) vs KB(f8 dark) NOT dead");
        check(!Position::from_fen("4kn2/8/8/8/8/8/8/4KN2 w - - 0 1").is_insufficient_material(), "KN vs KN NOT dead (helpmate exists)");
        check(!Position::from_fen("4k3/8/8/8/8/8/8/3NNK2 w - - 0 1").is_insufficient_material(), "KNN vs K NOT dead (helpmate exists)");
    }
    // 8. Mirror symmetry invariant
    {
        Position p = Position::from_fen("r1bqkbN1/pppppp1r/5p1p/8/8/6P1/PPPPP1PP/R1BQKBRn b Q - 0 1");
        Position m = p.mirror();
        check(m.mirror().fen() == p.fen(), "mirror() is an involution");
        check(m.turn == WHITE && m.castling_fen() == "q", "mirror() swaps turn and castling rights");
    }
    // 9. SAN roundtrip test
    {
        Game g(Position::startpos());
        for (const char* san : {"e4", "e5", "Nf3", "Nc6", "Bb5", "a6", "Ba4", "Nf6", "O-O", "Be7"}) {
            g.push_san(san);
        }
        check(g.pos.board_fen() == "r1bqk2r/1pppbppp/p1n2n2/4p3/B3P3/5N2/PPPP1PPP/RNBQ1RK1", "Ruy Lopez SAN replay");
    }

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "\n=== CALIBRATION SUMMARY ===\n"
              << "Passed: " << g_pass << "  Failed: " << g_fail
              << "  Total perft nodes: " << total_nodes
              << "  Elapsed: " << sec << " s (" << (total_nodes / sec / 1e6) << " Mnodes/s)\n";
    return g_fail == 0 ? 0 : 1;
}
