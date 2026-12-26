// verify_q2_remediations.cpp
// Clean-room C++20 (-std=c++20 -O3 -UNDEBUG -Wall -Wextra) dual-starter regression suite
// closing ALL 6 Q2 blocking bugs / ALL 9 Q2-certified counterexamples (CE-1 through CE-5c)
// with 26 exact dual-starter (s_0 vs s_0^dag, exact StateKey) legal witness pairs.

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace clean_chess;

static Position play_ucis(Position p, const std::vector<std::string>& ucis, const std::string& label) {
    for (size_t i = 0; i < ucis.size(); ++i) {
        Move m = Move::from_uci(ucis[i]);
        if (!p.is_legal(m)) {
            std::cerr << "[ILLEGAL] " << label << " ply " << (i + 1)
                      << " move " << ucis[i] << " in FEN: " << p.fen() << "\n";
            assert(false);
        }
        p = p.make_move_unchecked(m);
    }
    return p;
}

static int g_pass = 0;

static void verify_pair(const std::string& name,
                        const std::vector<std::string>& s0_moves,
                        const std::vector<std::string>& s0d_moves,
                        bool expect_mate = false,
                        bool expect_check = false) {
    Position s0 = Position::startpos();
    Position s0d = s0.mirror();
    assert(s0d.board_fen() == s0.board_fen() && s0d.castling == CR_ALL && s0d.turn == BLACK);
    Position v1 = play_ucis(s0, s0_moves, name + " [s0]");
    Position v2 = play_ucis(s0d, s0d_moves, name + " [s0^dag]");
    StateKey k1 = v1.state_key();
    StateKey k2 = v2.state_key();
    if (!(k1 == k2)) {
        std::cerr << "[MISMATCH] " << name << "\n"
                  << "  s0     (" << s0_moves.size() << "p): " << v1.fen4(true) << "\n"
                  << "  s0^dag (" << s0d_moves.size() << "p): " << v2.fen4(true) << "\n";
        assert(false);
    }
    if (expect_mate) assert(v1.is_checkmate());
    if (expect_check) assert(v1.in_check());
    ++g_pass;
    std::cout << "[PASS #Q" << g_pass << "] " << name
              << " (" << s0_moves.size() << "p vs " << s0d_moves.size() << "p, cr=";
    std::string cr;
    if (v1.castling & CR_WK) cr += 'K';
    if (v1.castling & CR_WQ) cr += 'Q';
    if (v1.castling & CR_BK) cr += 'k';
    if (v1.castling & CR_BQ) cr += 'q';
    if (cr.empty()) cr = "-";
    std::cout << cr << (v1.is_checkmate() ? ", MATE#" : (v1.in_check() ? ", CHK+" : "")) << ")\n";
}

static std::vector<std::string> cat(std::vector<std::string> a, const std::vector<std::string>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

int main() {
    // =========================================================================
    // BUG #1: CE-1 (X10a_CHK with qd8 & bf8 BOTH dead -> Depth-3 Pocket (B3-3))
    // Note: ALL non-checking depth-2 replies (incl. Q2's w1+a2a3 & w1+f2f3!)
    // close ALREADY at Depth 2! Checking ply-2 under pawn-sealed g1 closes at Depth 3 (#Q26).
    // =========================================================================
    const std::vector<std::string> ce1 = {
        "g1f3","g8f6","f3g5","f6h5","b1a3","h5f4","a3c4","f4h3","c4e5","h3g1",
        "g5h3","b8a6","e5c6","a6b8","c6d8","b8a6","d8e6","a6b8","e6f8","b8a6",
        "f8e6","a6b8","e6c5","b8a6","c5a4","a6c5","a4c3","c5e4","c3b5","e4d6",
        "b5d6"
    };
    {
        Position b = play_ucis(Position::startpos(), ce1, "CE-1 v1");
        assert(b.in_check() && !b.is_checkmate());
        auto ml = b.legal_moves();
        assert(ml.size() == 4);
        std::cout << "[CERTIFIED CE-1] Q2 verbatim 31p v_1 legal, in_check, 4 replies, FEN: "
                  << b.fen() << "\n";
    }

    // #Q1: CE-1 Depth-1 reply Ke8-f8
    verify_pair(
        "CE-1 Depth-1 reply Ke8-f8 (opp-color BN2 kill + Kf8-e8, Nd6+, Ke8-f8)",
        cat(ce1, {"e8f8"}),
        {"g8f6","g1f3","f6h5","f3g5","h5f4","b1a3","f4h3","a3c4","h3g1","g5h3",
         "b8a6","c4e5","a6b8","e5c6","b8a6","c6d8","a6b8","d8e6","b8a6","e6f8",
         "a6c5","f8e6","c5e4","e6c5","e4f6","c5a4","f6d5","a4c3","e8f8","c3d5",
         "f8e8","d5c3","e8f8","c3b5","f8e8","b5d6","e8f8"}
    );

    // #Q2: CE-1 Depth-1 reply Ke8-d8
    verify_pair(
        "CE-1 Depth-1 reply Ke8-d8 (opp-color BN2 kill + Kd8-e8, Nd6+, Ke8-d8)",
        cat(ce1, {"e8d8"}),
        {"g8f6","g1f3","f6h5","f3g5","h5f4","b1a3","f4h3","a3c4","h3g1","g5h3",
         "b8a6","c4e5","a6b8","e5c6","b8a6","c6d8","a6b8","d8e6","b8a6","e6f8",
         "a6c5","f8e6","c5e4","e6c5","e4f6","c5a4","f6d5","a4c3","e8d8","c3d5",
         "d8e8","d5c3","e8d8","c3b5","d8e8","b5d6","e8d8"}
    );

    // #Q3: CE-1 Depth-2 w_1 + a2-a3 (DISPROVES Q2 line 66 claim w1+a2a3 in U!)
    verify_pair(
        "CE-1 Depth-2 w_1 + a2-a3 (Pre-Capture Qd8-c7-b6-d8 + Nf4-h3 LAST!)",
        cat(ce1, {"c7d6","a2a3"}),
        {"g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","c7d6",
         "a2a3","d8c7","b1c3","c7b6","c3e4","b6d8",
         "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
         "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"}
    );

    // #Q4: CE-1 Depth-2 w_1 + f2-f3 (DISPROVES Q2 line 66 claim w1+f2f3 in U!)
    verify_pair(
        "CE-1 Depth-2 w_1 + f2-f3 (Pre-Capture Qd8-c7-b6-d8 + Nf4-h3 LAST!)",
        cat(ce1, {"c7d6","f2f3"}),
        {"g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","c7d6",
         "f2f3","d8c7","b1c3","c7b6","c3e4","b6d8",
         "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
         "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"}
    );

    // #Q5: CE-1 Depth-2 w_2 + a2-a3 (Pre-Capture Qd8-e7-f6-d8 + Nf4-h3 LAST!)
    verify_pair(
        "CE-1 Depth-2 w_2 (e7xd6) + a2-a3 (Pre-Capture Qd8-e7-f6-d8 + Nf4-h3 LAST!)",
        cat(ce1, {"e7d6","a2a3"}),
        {"g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","e7d6",
         "a2a3","d8e7","b1c3","e7f6","c3e4","f6d8",
         "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
         "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"}
    );

    // #Q6: CE-1 Depth-2 w_2 + f2-f3
    verify_pair(
        "CE-1 Depth-2 w_2 (e7xd6) + f2-f3 (Pre-Capture Qd8-e7-f6-d8 + Nf4-h3 LAST!)",
        cat(ce1, {"e7d6","f2f3"}),
        {"g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","e7d6",
         "f2f3","d8e7","b1c3","e7f6","c3e4","f6d8",
         "e4c5","a6b8","c5e6","b8a6","e6d8","a6b8","d8e6","b8a6","e6f8","a6c5",
         "f8e6","c5e4","e6f4","e4g5","f4e6","g5h3","e6f4","h3g1","f4h3"}
    );

    // #Q7: CE-1 Depth-2 w_1 + Nh3-g5 (unsealing ng1)
    verify_pair(
        "CE-1 Depth-2 w_1 + Nh3-g5 (unsealing ng1 via Qd8-c7-b6-d8)",
        cat(ce1, {"c7d6","h3g5"}),
        {"g8f6","g1f3","f6e4","f3d4","e4d6","d4b5","b8a6","b5d6","c7d6",
         "b1c3","d8c7","c3e4","c7b6","e4c5","b6d8",
         "c5e6","a6b8","e6d8","b8a6","d8e6","a6b8","e6f8","b8a6","f8e6","a6c5",
         "e6f4","c5e4","f4g6","e4g5","g6f4","g5h3","f4e6","h3g1","e6g5"}
    );

    // #Q8: X10a_CHK g7xf6 variant (bf8 dead, Nxf6+ -> g7xf6 -> a2-a3 via Bf8-g7-h6-f8!)
    verify_pair(
        "X10a_CHK Nxf6+ (bf8 dead) + g7xf6 + a2-a3 (Depth 2 via Bf8-g7-h6-f8)",
        {"g1f3","g8f6","f3g5","f6h5","b1a3","h5f4","a3c4","f4h3","c4e5","h3g1",
         "g5h3","b8a6","e5g6","a6b8","g6f8","b8a6","f8g6","a6c5","g6e5","c5e4",
         "e5g4","e4f6","g4f6","g7f6","a2a3"},
        {"b8a6","g1f3","a6c5","f3e5","c5e4","e5g4","e4f6","g4f6","g7f6",
         "a2a3","f8g7","b1c3","g7h6","c3e4","h6f8",
         "e4g5","g8h6","g5e6","h6f5","e6f8","f5d4","f8g6","d4e6","g6f4","e6g5",
         "f4d5","g5h3","d5f4","h3g1","f4h3"}
    );

    // =========================================================================
    // BUG #2: CE-2 (Door 4 X1_CASTLE_OO with open h-file rh8 attacking h1!)
    // =========================================================================
    const std::vector<std::string> ce2 = {
        "b1c3","b8c6","a1b1","a8b8","b1a1","b8a8","g1f3","g8f6","f3h4","f6e4",
        "h4g6","h7g6","c3b5","e4g3","b5d4","g3f1","d4f5","f1g3","h2g3","g6f5",
        "a1b1","c6b4","b1a1","b4d5","a1b1","d5f4","g3f4","a8b8","e1g1"
    };
    verify_pair(
        "CE-2 Door 4 O-O w/ open h-file rh8 attacking h1 (Pre-h7xg6 O-O + Corridor 5-Cycle!)",
        ce2,
        {"g8f6","g1f3","f6e4","b1c3","e4g3","a1b1","g3f1","b1a1","f1g3","f3h4",
         "g3e4","e1g1","b8c6","g1h1","a8b8","f1e1","b8a8","e1g1","a8b8","g1f1","b8a8","h1g1",
         "e4g3","h2g3","c6b4","h4g6","h7g6","c3b5","b4d5","b5d4","d5f4","d4f5","g6f5","g3f4","a8b8","a1b1"}
    );

    // =========================================================================
    // BUG #3: CE-3a, CE-3b, CE-3c (P2/P3 Seam Abyss: Non-Starved(u) -> Starved(v)!)
    // =========================================================================
    const std::vector<std::string> ce3a = {
        "g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
        "g3h1","f6e4","b1c3","e4g3","h2g3","b8c6","c3b1","c6e5","b1c3","e5c4",
        "c3b1","c4e3","f2e3"
    };
    // #Q10: CE-3a Depth-2 unseal (Nh1-f2)
    verify_pair(
        "CE-3a (v_{starve-X8c}) Depth-2 unseal (CE-3a + a7-a6 + Nh1-f2)",
        cat(ce3a, {"a7a6","h1f2"}),
        {"g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
         "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6e5","h1g1","e5c4","f4d3","c4e3",
         "f2e3","a7a6","d3f2"}
    );

    // #Q11: CE-3a Depth-4 pocket exit (2nd Black outer push + quiet W reply)
    verify_pair(
        "CE-3a (v_{starve-X8c}) Depth-4 pocket exit (CE-3a + a7-a6 + Nc3 + f7-f6 + Nb1)",
        cat(ce3a, {"a7a6","b1c3","f7f6","c3b1"}),
        {"g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
         "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6e5","h1g1","e5c4","f4d3","c4e3",
         "f2e3","a7a6","d3f2","f7f6","f2h1"}
    );

    // #Q12: CE-3a Depth-5 checking-ply-4 exit (Nb5-d6+ + c7xd6)
    const std::vector<std::string> ce3a_b5 = {
        "g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
        "g3h1","f6e4","b1c3","e4g3","h2g3","b8c6","c3b5","c6e5","b5a3","e5c4",
        "a3b5","c4e3","f2e3"
    };
    verify_pair(
        "CE-3a Depth-5 checking-ply-4 exit (a6, a3, f6, Nb5-d6+, c7xd6)",
        cat(ce3a_b5, {"a7a6","a2a3","f7f6","b5d6","c7d6"}),
        {"g8f6","b1c3","f6g8","c3b5","g8f6","b5d6","c7d6",
         "g1f3","d8c7","h1g1","c7b6","f3h4","b6d8",
         "h4f5","b8c6","f5g3","c6e5","g3h1","e5c4","a2a3","c4e3",
         "f2e3","f6e4","h1f2","a7a6","f2h1","e4g3","h2g3","f7f6"}
    );

    // #Q13: CE-3b (X3c check-evasion e7xf6 killing White's last knight -> Depth 0 B1!)
    const std::vector<std::string> ce3b = {
        "b1c3","b8c6","c3a4","c6b8","a4b6","a7b6","g1f3","b8c6","f3e5","c6b8",
        "e5g4","b8c6","g4f6","e7f6"
    };
    verify_pair(
        "CE-3b X3c check-evasion e7xf6 killing last W knight (Depth 0 B1 via Knight-Swap!)",
        ce3b,
        {"b8c6","g1f3","c6b8","f3e5","b8c6","e5g4","c6b8","g4f6","e7f6",
         "b1c3","f8e7","c3b5","e7d6","b5c3","d6f8","c3a4","b8c6","a4b6","a7b6"}
    );

    // #Q14 & #Q15: CE-3c (X6d sealed-corner b3xc4 killing Black's last knight -> Depth-5 pocket!)
    const std::vector<std::string> ce3c = {
        "b1c3","g8f6","a1b1","f6g8","c3a4","g8f6","a4c5","f6g8","c5b3","g8f6",
        "b3a1","f6e4","g1f3","e4c5","f3g1","c5b3","a2b3","b8c6","g1f3","c6a5",
        "f3g1","a5c4","b3c4"
    };
    verify_pair(
        "CE-3c (sealed-corner X6d b3xc4) Depth-2 unseal (CE-3c + a7-a6 + Na1-b3)",
        cat(ce3c, {"a7a6","a1b3"}),
        {"g8f6","b1c3","f6e4","c3b5","e4c5","b5d4","c5b3","a2b3",
         "b8c6","a1a2","c6b8","a2a3","b8c6","a3a1","c6a5","a1b1","a5c4",
         "b3c4","a7a6","d4b3"}
    );
    verify_pair(
        "CE-3c (sealed-corner X6d b3xc4) Depth-4 pocket exit (CE-3c + a7-a6 + Nf3 + f7-f6 + Ng1)",
        cat(ce3c, {"a7a6","g1f3","f7f6","f3g1"}),
        {"g8f6","b1c3","f6e4","c3b5","e4c5","b5d4","c5b3","a2b3",
         "b8c6","a1a2","c6b8","a2a3","b8c6","a3a1","c6a5","a1b1","a5c4",
         "b3c4","a7a6","d4b3","f7f6","b3a1"}
    );

    // #Q16: Unsealed X6d a2xb3 (WQ=0) killing Black's last knight -> Depth 0 B1!
    verify_pair(
        "Unsealed X6d a2xb3 (WQ=0) killing Black's last knight (Depth 0 B1!)",
        {"b1c3","g8f6","a1b1","f6e4","b1a1","e4g3","h2g3","b8c6","c3b1","c6a5","g1f3","a5b3","a2b3"},
        {"b8c6","g1f3","c6a5","f3g1","a5b3","a2b3",
         "g8f6","a1a2","f6g8","a2a3","g8f6","a3a1","f6e4","g1f3","e4g3","h2g3"}
    );

    // =========================================================================
    // BUG #4: CE-4a, CE-4b, CE-4c (G3-Seal on X9a, X9b, and Black nh1 on X8c)
    // =========================================================================
    const std::vector<std::string> ce4a = {
        "b1c3","g8f6","a1b1","f6g8","c3a4","g8f6","a4c5","f6g8","c5b3","g8f6",
        "b3a1","f6e4","g1f3","e4c5","f3g1","c5b3","a2b3","b8c6","g1f3","c6b4",
        "f3g1","b4a2","g1f3","a2c1"
    };
    verify_pair(
        "CE-4a X9a on G3-Seal(a1) (Depth 0 B1 via Pre-Seal Qd1-c1-b1-d1!)",
        ce4a,
        {"b8c6","b1c3","c6a5","c3a4","a5b3","a4c5","b3c1","g1f3","c1b3",
         "d1c1","b3a5","c1b1","a5c6","b1d1","c6b4","a1b1","g8f6","c5b3","f6e4","b3a1","e4c5",
         "f3g1","c5b3","a2b3","b4a2","g1f3","a2c1"}
    );

    const std::vector<std::string> ce4b = {
        "g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
        "g3h1","f6e4","b1c3","e4g3","h2g3","b8c6","c3b1","c6e5","b1c3","e5c4",
        "c3b1","c4e3","b1c3","e3f1"
    };
    verify_pair(
        "CE-4b X9b on G3-Seal(h1) (Depth 0 B1 via Pre-Seal Rh1-g1-f1-h1!)",
        ce4b,
        {"b8c6","g1f3","c6e5","f3h4","e5c4","h4f5","c4e3","b1c3","e3f1",
         "h1g1","f1e3","g1f1","g8f6","f1h1","f6e4","h1g1","e3c4","f5g3","c4e3","g3h1","e4g3",
         "h2g3","e3f1"}
    );

    const std::vector<std::string> ce4c = {
        "g1f3","b8c6","h1g1","a8b8","f3g5","g8f6","g5f3","f6e4","f3g5","e4g3",
        "g5f3","g3h1","f3g5","c6d4","g5f3","d4f5","f3g5","f5g3","h2g3","b8a8","f2f3"
    };
    verify_pair(
        "CE-4c X8c w/ BLACK nh1 on h1 (Depth 0 B1 via 13-ply Conjugated Black-Unseal Cycle!)",
        ce4c,
        {"b8c6","g1f3","a8b8","h1g1","g8f6","f3g5","f6e4","g5f3","e4g3","f3g5","g3h1","g5f3",
         "c6d4","f3g5","d4f5","g5f3","f5g3","h2g3","b8a8","f3g5","a8b8","f2f3","b8a8",
         "b1a3","h1f2","g1h1","f2g4","h1h2","g4e5","h2h3","e5g4","h3h1","g4f2","h1g1","f2h1","a3b1"}
    );

    // =========================================================================
    // BUG #5: CE-5a, CE-5b, CE-5c (Regime-II dead Qd1, dead-slider X3b_EP, X10b R x R)
    // =========================================================================
    const std::vector<std::string> ce5a = {
        "b1c3","g8f6","a1b1","h8g8","b1a1","g8h8","c3a4","f6e4","a4b6","a7b6",
        "g1f3","e4c3","f3g5","c3d1","g5e4","d1e3","f2e3","b8c6","e4c5","c6d4",
        "e3d4","b6c5","a1b1","c5d4","b1a1","d4d3","c2d3"
    };
    verify_pair(
        "CE-5a X3c Regime II c2xd3 w/ Qd1 dead (Depth 0 B1 via Direct Knight Liquidation!)",
        ce5a,
        {"g8f6","b1c3","h8g8","a1b1","g8h8",
         "g1f3","f6e4","f3e5","e4c3","e5c6","c3d1","c6a7","d1f2",
         "a7b5","f2e4","b5d4","e4c5","d4b3","b8a6","b3c5",
         "a6c5","b1a1","c5d3","c2d3"}
    );

    // CE-5b base u: Qd1 + Bf1 BOTH dead, full KQkq, a2 & h2 BOTH home!
    const std::vector<std::string> ce5b_u = {
        "b1c3","g8f6","c3a4","f6e4","a4b6","a7b6",
        "g1f3","e4c3","f3g5","c3d1","g5f3","d1c3","f3g5","c3e4",
        "g5f3","e4g3","f3g5","g3f1","g5e6","f1e3","f2e3","b8c6",
        "e6g5","h7h6","g5e6","c6d4","e6c5","b6c5","e3d4","c5d4"
    };
    {
        Position bu = play_ucis(Position::startpos(), ce5b_u, "CE-5b u");
        assert(bu.castling == CR_ALL);
        std::cout << "[CERTIFIED CE-5b u] Qd1+Bf1 BOTH dead, full KQkq, a2 & h2 HOME, FEN: "
                  << bu.fen() << "\n";
    }
    verify_pair(
        "CE-5b X3b_EP non-EP c2-c4 + f7-f6 (Qd1+Bf1 dead, full KQkq, a2/h2 home!)",
        cat(ce5b_u, {"c2c4","f7f6"}),
        {"g8f6","c2c3","f6e4","b1a3","e4g3","a3c4","g3f1","c4b6","a7b6",
         "g1f3","f1e3","f3g5","e3d1","g5f3","d1e3","f2e3","b8c6",
         "f3g5","h7h6","g5e6","c6d4","e6c5","b6c5","e3d4","c5d4","c3c4","f7f6"}
    );
    verify_pair(
        "CE-5b X3b_EP EP reply c2-c4 + d4xc3 e.p. (Qd1+Bf1 dead, full KQkq, a2/h2 home!)",
        cat(ce5b_u, {"c2c4","d4c3"}),
        {"g8f6","b1c3","f6e4","g1f3","e4g3","f3e5","g3f1","e5g4","f1e3","g4e5","e3d1","e5g4",
         "d1f2","g4e3","f2e4","c3e4","h7h6","e4c5","a7a5","c5a6","b8a6",
         "e3d5","a6b4","d5b4","a5b4","c2c3","b4c3"}
    );
    verify_pair(
        "CE-5b X3b_EP EP reply e2-e4 + d4xe3 e.p. (Qd1+Bf1 dead, full KQkq, a2/h2 home!)",
        cat(ce5b_u, {"e2e4","d4e3"}),
        {"g8f6","e2e3","f6e4","d1g4","e4g3","b1c3","g3f1","c3a4","f1e3",
         "a4b6","a7b6","g1f3","e3f5","g4f5","b8c6","f3g5","c6e5","g5e4","e5c4","e4c5","c4e3",
         "f5e5","h7h6","e5e4","b6c5","e4d4","c5d4","f2e3","d4e3"}
    );

    // #Q24 & #Q25: CE-5c (X10b non-checking open-file Ra1xra8 & Rh1xrh8 w/ bf8 alive)
    verify_pair(
        "CE-5c X10b non-checking open-file Ra1xra8 (Ra8-a7-a6-a8, cr=Kk)",
        {"b1c3","b8c6","c3a4","c6a5","a4b6","a7b6","g1f3","a5b3","a2b3","g8f6","a1a8"},
        {"b8c6","b1c3","c6a5","c3a4","a5b3","a4b6","a7b6","a2b3","g8f6","g1f3",
         "f6g8","a1a8","g8f6","a8a7","f6g8","a7a6","g8f6","a6a8"}
    );
    verify_pair(
        "CE-5c X10b non-checking open-file Rh1xrh8 w/ bf8 ALIVE (Rh8-h7-h6-h8, cr=Qq)",
        {"g1f3","g8f6","f3h4","f6h5","h4g6","h7g6","b1c3","h5g3","h2g3","b8c6","h1h8"},
        {"g8f6","g1f3","f6h5","f3h4","h5g3","h4g6","h7g6","h2g3","b8c6","b1c3",
         "c6b8","h1h8","b8c6","h8h7","c6b8","h7h6","b8c6","h6h8"}
    );

    // #Q26: X10a_CHK Depth-3 checking ply-2 subcase (f3+h3 sealed ng1, Nxd6+, cxd6, Nf6+, gxf6)
    verify_pair(
        "X10a_CHK Depth-3 checking ply-2 (f3+h3 sealed ng1, Nxd6+, cxd6, Nf6+, gxf6)",
        {"g1f3","g8f6","f3g5","f6h5","b1a3","h5f4","a3c4","f4h3","c4e5","h3g1",
         "f2f3","b8a6","h2h3","a6b8","g5e4","b8a6","e5c6","a6b8","c6d8","b8a6",
         "d8e6","a6b8","e6f8","b8a6","f8e6","a6b8","e6c5","b8c6","c5a4","c6a5",
         "a4c3","a5c4","c3b5","c4d6","b5d6","c7d6","e4f6","g7f6"},
        {"g8f6","g1f3","f6h5","f3g5","h5f4","g5e4","f4h3","e4f6","g7f6",
         "f2f3","f8g7","b1a3","g7h6","a3c4","h6f8",
         "c4e5","h3g1","h2h3","b8a6","e5c6","a6b8","c6d8","b8a6","d8e6","a6b8",
         "e6f8","b8a6","f8e6","a6b8","e6c5","b8c6","c5a4","c6a5","a4c3","a5c4",
         "c3b5","c4d6","b5d6","c7d6"}
    );

    // =========================================================================
    // ROUND-2 AUDIT REMEDIATIONS (#Q27-#Q31): CE-R2-1, CE-R2-2, Ke1-f2, a7xNb6, CE-R2-3
    // =========================================================================
    // #Q27: CE-R2-1 (X8c Ng4-f2 plug Depth-6 closure under (B3-6))
    const std::vector<std::string> ce_r2_1 = {
        "g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
        "g3h1","f6e4","b1a3","e4g3","h2g3","b8c6","a3c4","c6b4","c4e5","b4d5",
        "e5g4","d5e3","f2e3"
    };
    verify_pair(
        "CE-R2-1 (X8c Ng4-f2 plug) Depth-6 closure (+ a6, a3, f6, Ng4-f2, h6, Ra1-b1)",
        cat(ce_r2_1, {"a7a6","a2a3","f7f6","g4f2","h7h6","a1b1"}),
        {"g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
         "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6b4","h1g1","b4d5",
         "b1a3","d5b4","a1b1","b4d5","a3c4","d5b4","a2a3","b4d5","c4e5","d5b4","e5g4","b4d5",
         "f4d3","d5e3","f2e3","a7a6","d3f2","f7f6","f2h1","h7h6","g4f2"}
    );

    // #Q28: CE-R2-2 (X6d sealed b3xc4 Nd4-b3 plug Depth-6 closure under (B3-6))
    const std::vector<std::string> ce_r2_2 = {
        "b1c3","g8f6","a1b1","f6g8","c3a4","g8f6","a4c5","f6g8","c5b3","g8f6",
        "b3a1","f6e4","g1f3","e4c5","f3g1","c5b3","a2b3","b8c6","g1f3","c6a5",
        "f3d4","a5c4","b3c4"
    };
    verify_pair(
        "CE-R2-2 (X6d Nd4-b3 plug) Depth-6 closure (+ a6, h3, f6, Nd4-b3, h6, Rh1-g1)",
        cat(ce_r2_2, {"a7a6","h2h3","f7f6","d4b3","h7h6","h1g1"}),
        {"g8f6","b1c3","f6e4","c3a4","e4c5","g1f3","c5b3","a2b3",
         "b8c6","a1a2","c6b8","a2a3","b8c6","a3a1","c6a5","a1b1","a5c6",
         "h1g1","c6a5","h2h3","a5c6","a4c5","c6a5","f3d4","a5c4",
         "b3c4","a7a6","c5b3","f7f6","b3a1","h7h6","d4b3"}
    );

    // #Q29: CE-3a (WQ=0) + a7-a6 + Ke1-f2 Depth-2 closure (f2xe3 FIRST + Ke1-f2-g3-f3-f2 + h2xg3 LAST!)
    const std::vector<std::string> ce3a_wq0 = {
        "g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
        "g3h1","f6e4","b1c3","e4g3","h2g3","b8c6","a1b1","c6e5","b1a1","e5c4",
        "c3b1","c4e3","f2e3"
    };
    verify_pair(
        "CE-3a (WQ=0) + a7-a6 + Ke1-f2 Depth-2 closure (f2xe3 FIRST + Ke1-f2-g3-f3-f2 + h2xg3 LAST!)",
        cat(ce3a_wq0, {"a7a6","e1f2"}),
        {"b8c6","g1f3","c6e5","h1g1","e5c4","f3h4","c4e3","f2e3",
         "g8f6","h4f5","f6g8","f5g3","g8f6","g3h1","f6g8","b1c3","g8f6",
         "a1b1","f6g8","b1a1","g8f6","c3b1","f6g8","e1f2","g8f6","f2g3","f6g8","g3f3","g8f6",
         "f3f2","a7a6","b1c3","f6h5","c3b1","h5g3","h2g3"}
    );

    // #Q30: CE-3a Ply-1 Black outer capture a7xNb6 -> Depth-4 closure
    const std::vector<std::string> ce3a_b6 = {
        "g1f3","g8f6","h1g1","f6g8","f3h4","g8f6","h4f5","f6g8","f5g3","g8f6",
        "g3h1","f6e4","a2a3","e4g3","h2g3","b8c6","b1c3","c6e5","c3a4","e5c4",
        "a4b6","c4e3","f2e3"
    };
    verify_pair(
        "CE-3a Ply-1 Black outer capture a7xNb6 -> Depth-4 closure (a7xb6, Ra1-a2, f7-f6, Ra2-a1)",
        cat(ce3a_b6, {"a7b6","a1a2","f7f6","a2a1"}),
        {"g8f6","g1h3","f6e4","h3f4","e4g3","h2g3",
         "b8c6","h1h2","c6b8","h2h3","b8c6","h3h1","c6e5","h1g1","e5c4",
         "a2a3","c4e5","b1c3","e5c4","a1a2","c4e5","c3a4","e5c4","a2a1","c4e5",
         "a4b6","e5c4","f4d3","c4e3","f2e3","a7b6","d3f2","f7f6","f2h1"}
    );

    // #Q31: CE-R2-3 (X10a_CHK Starved-on-White at u: Ng8 x nf6+ -> Depth-0 B1 closure!)
    verify_pair(
        "CE-R2-3 (X10a_CHK Starved-on-White at u: Ng8xnf6+) -> Depth-0 B1!",
        {"g1f3","g8f6","f3h4","f6e4","h4f5","b8c6","f5h6","c6b8","h6g8","h7h6",
         "b1c3","b8c6","c3a4","c6b8","a4b6","a7b6","a2a3","e4f6","g8f6"},
        {"g8f6","b1c3","f6e4","c3a4","h7h6","a4b6","a7b6",
         "g1f3","b8c6","f3g5","c6b8","g5e4","b8c6","a2a3","c6b8","e4f6"},
        false, true
    );

    assert(g_pass == 31);
    std::cout << "\nALL 31/31 Q2 REMEDIATION DUAL-STARTER WITNESSES (CE-1..CE-5c + CE-R2-1..3) PASSED 100%!\n";
    return 0;
}
