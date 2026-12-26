// ============================================================================
// P3 — Part 3 (Q3 Round-2 Cold-Audit Remediation & Formal Lifting Verifier):
//   - SUITE Q3-1: ALL 6 Dead-Slider Starved `X3a`/`X3c` Counterexamples
//                 (`CE-P3-1a/1b/1c/1d`, `CE-P3-2a/2b`) closed via `(B3-2)`
//                 (non-check Depth 1 + checking Depth 2 + `CE-R2-P3-2` Depth-1
//                 2-knight mates `Nb5-c7#`/`Nf5-g7#`/`Nf5xg7#` directly in P!)
//                 + `W1 bf8-dead e7-e5`
//   - SUITE Q3-2: ALL 4 Sealed-Corner Last-Shuttle-Capture Counterexamples
//                 (`CE-P3-3a`, `CE-P3-3b`, `CE-P3-5a`, `CE-P3-5b`) + `CE-R2-P3-1`
//                 Depth-4 + `bf8`-dead `CE-P3-5a` Depth-5 + `Q2` sync `(B3-6)`
//                 + EXHAUSTIVE Guard-G2-Clean Zero-Mate Sweep across ALL 3 pockets!
//   - SUITE Q3-3: `CE-P3-4` (`P_kill_g1` with dead `qd8+bf8`) closed via `(B3-3)`
//   - SUITE Q3-4: ALL 9 `Q3` Piece-Assisted Starved States (`b8, b1, h7, a2, g1`,
//                 32-piece `b8+g8` 0-cap double-trap, + dead-slider/`Kd1` `f1, f8, e1`)!
//   - SUITE Q3-5: EXHAUSTIVE `132 / 132` `BQ=0/BK=0` White-Starved Regime-II states
//                 (`120` K_2 + `12` P_3 rook states = `2,392` exits incl. ALL `16`
//                 `X8a_ROOK_LAST_CR_F_VAC` exits!), Starved `X9b` (unsealed &
//                 `G3-Seal`), Starved `G3-Seal X9a`, Starved Open-`h`-File `O-O`
//                 (`CE-2`, incl. `cr -> 0`), & Starved Black-`nh1` `X8c` (`CE-4c`)!
//   - Exports every witness pair to `p3_q3_witnesses.txt` for independent
//     `python-chess 2.0.0` dual-engine verification!
//
// Compile:
//   clang++ -std=c++20 -O3 -UNDEBUG -Wall -Wextra -Werror \
//     -I/Users/computer/checkmate-work/include p3_part3_q3_remediation.cpp \
//     -o p3_part3_q3_remediation
// ============================================================================
#include "p3_choreographer.hpp"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;
using namespace p3;

static constexpr uint8_t WK = CR_WK, WQ = CR_WQ, BK = CR_BK, BQ = CR_BQ;

static std::vector<Move> parse_uci_seq(const std::string& line) {
    std::istringstream iss(line);
    std::string tok;
    std::vector<Move> out;
    while (iss >> tok) out.push_back(Move::from_uci(tok));
    return out;
}

static std::string moves_to_str(const std::vector<Move>& ms) {
    std::string s;
    for (size_t i = 0; i < ms.size(); ++i) {
        if (i) s += ' ';
        s += ms[i].to_uci();
    }
    return s;
}

struct RemStats {
    int total = 0, closed = 0, failed = 0;
    std::map<std::string, int> by_tag;
    std::ofstream dump;

    explicit RemStats(const std::string& dump_path) : dump(dump_path) {
        assert(dump.is_open());
    }

    void record(const std::string& tag, bool ok, const std::string& label,
                Color s1, const std::vector<Move>& g1,
                Color s2, const std::vector<Move>& g2) {
        ++total;
        if (ok) {
            assert(s1 != s2);
            Position p1 = replay_and_verify(s1, g1, true);
            Position p2 = replay_and_verify(s2, g2, true);
            if (p1.state_key() == p2.state_key()) {
                ++closed;
                by_tag[tag]++;
                // Format: TAG|LABEL|S1|G1|S2|G2
                dump << tag << "|" << label << "|"
                     << (s1 == WHITE ? "W" : "B") << "|" << moves_to_str(g1) << "|"
                     << (s2 == WHITE ? "W" : "B") << "|" << moves_to_str(g2) << "\n";
                return;
            }
            std::cerr << "[KEY MISMATCH] " << tag << " :: " << label
                      << "\n  p1=" << p1.fen() << "\n  p2=" << p2.fen() << "\n";
        } else {
            std::cerr << "[FAIL] " << tag << " :: " << label << "\n";
        }
        ++failed;
    }
};

// Shared choreography helpers
static bool vacate_knight(Choreographer& ch, Color c, int from_sq,
                          uint64_t avoid_dst = 0, uint64_t avoid_transit = 0) {
    if (ch.pos().mailbox[from_sq] != (c == WHITE ? int(KNIGHT) : -int(KNIGHT))) return true;
    int opp_k = ch.pos().king_square(!c);
    uint64_t chk = knight_attacks(opp_k);
    static constexpr int PREF[] = {
        D4, E4, D5, E5, C4, F4, C5, F5, C3, D3, E3, C6, D6, E6,
        B4, G4, B5, G5, B3, G3, B6, G6, A4, H4, A5, H5, A3, H3, A6, H6
    };
    for (int dst : PREF) {
        if (ch.pos().has_piece(dst)) continue;
        if ((avoid_dst | avoid_transit) & bb_sq(dst)) continue;
        if (chk & bb_sq(dst)) continue;
        auto path = bfs_knight_path(ch.pos(), c, from_sq, dst, avoid_transit);
        if (!path.empty()) return ch.walk_knight(c, from_sq, dst, avoid_transit);
    }
    return false;
}

static bool park_home(Choreographer& ch, Color c, uint64_t av = 0, int single_tgt = NO_SQ) {
    int h1 = (c == WHITE) ? B1 : B8;
    int h2 = (c == WHITE) ? G1 : G8;
    uint64_t kn = ch.pos().pieces(c, KNIGHT);
    int cnt = std::popcount(kn);
    if (cnt == 0) return true;
    if (cnt == 2) {
        if ((kn & bb_sq(h1)) && (kn & bb_sq(h2))) return true;
        int n1 = std::countr_zero(kn);
        int n2 = std::countr_zero(kn & (kn - 1));
        if (n1 == h1) return ch.walk_knight(c, n2, h2, av);
        if (n2 == h1) return ch.walk_knight(c, n1, h2, av);
        if (n1 == h2) return ch.walk_knight(c, n2, h1, av);
        if (n2 == h2) return ch.walk_knight(c, n1, h1, av);
        return ch.walk_knight(c, n1, h1, av) && ch.walk_knight(c, n2, h2, av);
    }
    int n1 = std::countr_zero(kn);
    int tgt = (single_tgt != NO_SQ) ? single_tgt : h1;
    return (n1 == tgt) ? true : ch.walk_knight(c, n1, tgt, av);
}

static bool exec_sac(Choreographer& ch, Color capturer, Move cap_move,
                     uint64_t av = 0, int pref_sq = NO_SQ, uint64_t bfs_av = 0) {
    Color victim = !capturer;
    int v_sq = ch.pick_knight(victim, pref_sq);
    if (v_sq == NO_SQ) return false;
    int dst = cap_move.to;
    if (!ch.walk_knight(victim, v_sq, dst, av | bb_sq(cap_move.from), false, false, bfs_av)) {
        uint64_t other = ch.pos().pieces(victim, KNIGHT) & ~bb_sq(v_sq);
        if (!other) return false;
        v_sq = std::countr_zero(other);
        if (!ch.walk_knight(victim, v_sq, dst, av | bb_sq(cap_move.from), false, false, bfs_av))
            return false;
    }
    return ch.play_with_lift(capturer, cap_move, av | bb_sq(dst));
}

static bool sync_double_death(Choreographer& ch, Move w_cap, Move b_cap, uint64_t av = 0) {
    assert(std::popcount(ch.pos().pieces(WHITE, KNIGHT)) == 1);
    assert(std::popcount(ch.pos().pieces(BLACK, KNIGHT)) == 1);
    int wN = std::countr_zero(ch.pos().pieces(WHITE, KNIGHT));
    int bN = std::countr_zero(ch.pos().pieces(BLACK, KNIGHT));
    int dW = b_cap.to, dB = w_cap.to;
    int wK = ch.pos().king_square(WHITE), bK = ch.pos().king_square(BLACK);
    uint64_t chkW = knight_attacks(bK), chkB = knight_attacks(wK);
    uint64_t candW = knight_attacks(dW) & ~ch.pos().occ_all & ~chkW & ~bb_sq(dB) & ~av;
    if ((knight_attacks(dW) & bb_sq(wN)) && !(chkW & bb_sq(wN))) candW |= bb_sq(wN);
    uint64_t candB = knight_attacks(dB) & ~ch.pos().occ_all & ~chkB & ~bb_sq(dW) & ~av;
    if ((knight_attacks(dB) & bb_sq(bN)) && !(chkB & bb_sq(bN))) candB |= bb_sq(bN);

    auto ordered = [](uint64_t m) {
        std::vector<int> mid, edge;
        while (m) {
            int s = std::countr_zero(m); m &= m - 1;
            int r = sq_rank(s);
            if (r >= 2 && r <= 5) mid.push_back(s); else edge.push_back(s);
        }
        mid.insert(mid.end(), edge.begin(), edge.end());
        return mid;
    };
    for (int pW : ordered(candW)) {
        for (int pB : ordered(candB)) {
            if (pW == pB) continue;
            Choreographer tmp = ch;
            int curW = std::countr_zero(tmp.pos().pieces(WHITE, KNIGHT));
            int curB = std::countr_zero(tmp.pos().pieces(BLACK, KNIGHT));
            uint64_t avW = av | bb_sq(dW) | bb_sq(dB) | ((curB != pB) ? bb_sq(pB) : 0ULL);
            if (!tmp.walk_knight(WHITE, curW, pW, avW)) continue;
            curB = std::countr_zero(tmp.pos().pieces(BLACK, KNIGHT));
            if (!tmp.walk_knight(BLACK, curB, pB, av | bb_sq(dW) | bb_sq(dB))) continue;
            if (tmp.pos().turn == WHITE) {
                tmp.push(Move(pW, dW)); tmp.push(Move(pB, dB));
                tmp.push(w_cap); tmp.push(b_cap);
            } else {
                tmp.push(Move(pB, dB)); tmp.push(Move(pW, dW));
                tmp.push(b_cap); tmp.push(w_cap);
            }
            ch = std::move(tmp);
            return true;
        }
    }
    return false;
}

static std::vector<Move> white_slider_3cyc(int f) {
    switch (f) {
        case 1: return {Move(C1, B2), Move(B2, A3), Move(A3, C1)};
        case 2: return {Move(D1, C2), Move(C2, B3), Move(B3, D1)};
        case 3: return {Move(C1, D2), Move(D2, E3), Move(E3, C1)};
        case 4: return {Move(F1, E2), Move(E2, D3), Move(D3, F1)};
        case 6: return {Move(F1, G2), Move(G2, H3), Move(H3, F1)};
        default: return {};
    }
}

static std::vector<Move> black_slider_3cyc(int f) {
    switch (f) {
        case 1: return {Move(C8, B7), Move(B7, A6), Move(A6, C8)};
        case 2: return {Move(D8, C7), Move(C7, B6), Move(B6, D8)};
        case 3: return {Move(C8, D7), Move(D7, E6), Move(E6, C8)};
        case 4: return {Move(F8, E7), Move(E7, D6), Move(D6, F8)};
        case 6: return {Move(F8, G7), Move(G7, H6), Move(H6, F8)};
        default: return {};
    }
}

// ============================================================================
// SUITE Q3-1: DEAD-SLIDER STARVED `X3a` / `X3c` `(B3-2)` CLOSURE
//   Exact Q3 Counterexamples: CE-P3-1a, 1b, 1c, 1d, CE-P3-2a, 2b
//   + Checking ply-1 -> Depth-2 collapse + W1 bf8-dead `e7-e5` (Depth-0 B1)!
// ============================================================================
static void run_suite_q3_1(RemStats& st) {
    std::cout << "\n=== SUITE Q3-1: CE-P3-1a/1b/1c/1d & CE-P3-2a/2b (DEAD-SLIDER X3a/X3c (B3-2) CLOSURE) ===\n";

    // --- CE-P3-1a: Regime I, qd8 dead, a2xb3xc4, 20... c7-c6 ---
    {
        auto pref = parse_uci_seq(
            "b1a3 b8a6 a3c4 a6b8 c4a5 b8a6 a5c6 a6b8 c6d8 b8a6 d8c6 a6b8 c6b4 b8a6 b4d5 a6b8 "
            "d5c3 b8a6 c3b1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 b1a3 g8f6 "
            "a3b1 f6e4 b1a3 e4d6 a3b1 d6c4 b3c4");
        Position u = replay_and_verify(WHITE, pref, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0 && !u.has_piece(D8));
        std::vector<Move> g_v = pref; g_v.push_back(Move(C7, C6));
        Position v = u.push(Move(C7, C6));
        assert(!v.is_checkmate() && v.turn == WHITE);

        // Depth-1 non-checking children: `f2-f3`, `Nb1-c3`, `Ra1-a2`, `c4-c5` (X6b!)
        for (Move mw : {Move(F2, F3), Move(B1, C3), Move(A1, A2), Move(C4, C5)}) {
            assert(v.is_legal(mw));
            Position w = v.push(mw);
            std::vector<Move> g_o = g_v; g_o.push_back(mw);
            Choreographer ch(BLACK);
            bool ok = false;
            if (mw == Move(C4, C5)) {
                // X6b Pawn-Knight Commutation (`a2xb3, b3-b4, b4xc5`) + early `c7-c6` (no qd8 needed!)
                ok = ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                     ch.walk_knight(WHITE, D8, B1) &&
                     ch.play_with_lift(BLACK, Move(C7, C6)) &&
                     exec_sac(ch, WHITE, Move(A2, B3), 0, B8) &&
                     ch.play_with_lift(WHITE, Move(B3, B4)) &&
                     park_home(ch, WHITE) &&
                     ch.walk_knight(BLACK, G8, C5, bb_sq(B4));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(B4, C5)); ok = (ch.pos().state_key() == w.state_key()); }
                else ok = false;
            } else {
                // Pre-Death Inversion: play `c7-c6` + `Qd8-c7-b6-d8` BEFORE `Nxd8`, then `mw`, then `b3xc4` LAST!
                ok = ch.play_with_lift(BLACK, Move(C7, C6)) &&
                     ch.play_seq_for(BLACK, black_slider_3cyc(2)) &&
                     ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                     ch.walk_knight(WHITE, D8, (mw == Move(B1, C3)) ? C3 : B1) &&
                     exec_sac(ch, WHITE, Move(A2, B3), (mw == Move(B1, C3)) ? bb_sq(C3) : 0ULL, B8);
                if (ok && mw == Move(F2, F3)) ok = ch.play_with_lift(WHITE, Move(F2, F3));
                if (ok && mw == Move(A1, A2)) ok = ch.play_with_lift(WHITE, Move(A1, A2));
                uint64_t av = (mw == Move(B1, C3)) ? bb_sq(C3) : (mw == Move(A1, A2) ? bb_sq(A2) : 0ULL);
                if (ok && mw != Move(B1, C3)) ok = park_home(ch, WHITE, av);
                if (ok) ok = ch.walk_knight(BLACK, G8, C4, av | bb_sq(B3));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(B3, C4)); ok = (ch.pos().state_key() == w.state_key()); }
                else ok = false;
            }
            st.record("Q3-1(CE-P3-1a):Depth1", ok, "CE-P3-1a + " + mw.to_uci(), WHITE, g_o, BLACK, ch.history);
        }

        // Depth-2 checking White child: `v_chk` (with White Nb5 instead of Nb1, playing `Nb5-d6+` -> `e7xd6` & `Ke8-d8`!)
        {
            Choreographer ch_u(WHITE);
            assert(ch_u.walk_knight(WHITE, B1, D8, 0, false, true));
            assert(ch_u.walk_knight(WHITE, D8, B5));
            assert(exec_sac(ch_u, WHITE, Move(A2, B3), bb_sq(B5), B8));
            assert(ch_u.walk_knight(BLACK, G8, C4, bb_sq(B3) | bb_sq(B5)));
            assert(ch_u.pos().turn == WHITE);
            ch_u.push(Move(B3, C4));
            ch_u.push(Move(C7, C6));
            ch_u.push(Move(B5, D6)); // `Nb5-d6+` checking Ke8 at Depth 1!
            Position w_chk = replay_and_verify(WHITE, ch_u.history, true);
            assert(w_chk.in_check(BLACK) && !w_chk.is_checkmate());
            auto reps = w_chk.legal_moves(false);
            assert(reps.size() == 2); // `e7xd6` and `Ke8-d8`!
            for (Move rep : reps) {
                Position z = w_chk.push(rep);
                std::vector<Move> g_o = ch_u.history; g_o.push_back(rep);
                Choreographer ch(BLACK);
                bool ok = false;
                if (rep == Move(E7, D6)) {
                    // `e7xd6` early + `Qd8-e7-f6-d8` 3-cycle BEFORE `Nxd8`, hold `c7-c6` LAST!
                    ok = ch.walk_knight(WHITE, B1, B5) &&
                         ch.play_with_lift(WHITE, Move(B5, D6)); // Wait: B5->D6+ gives check!
                    Choreographer ch2(BLACK);
                    ok = ch2.walk_knight(WHITE, B1, B5);
                    if (ok && ch2.pos().turn == BLACK) { ch2.push(Move(G8, F6)); }
                    if (ok && ch2.pos().turn == WHITE) {
                        ch2.push(Move(B5, D6));
                        ch2.push(Move(E7, D6));
                        if (ch2.pos().has_piece(F6)) ok = ch2.walk_knight(BLACK, F6, G8);
                        if (ok) ok = ch2.play_seq_for(BLACK, {Move(D8, E7), Move(E7, F6), Move(F6, D8)}) &&
                                     ch2.walk_knight(WHITE, G1, D8, 0, false, true) &&
                                     ch2.walk_knight(WHITE, D8, G1) &&
                                     exec_sac(ch2, WHITE, Move(A2, B3), 0, B8) &&
                                     park_home(ch2, WHITE, 0, G1) &&
                                     ch2.walk_knight(BLACK, G8, C4, bb_sq(B3));
                        if (ok && ch2.pos().turn == WHITE) {
                            ch2.push(Move(B3, C4));
                            ch2.push(Move(C7, C6));
                            ok = (ch2.pos().state_key() == z.state_key());
                            if (ok) ch = std::move(ch2);
                        } else ok = false;
                    } else ok = false;
                } else {
                    // `Ke8-d8`: `c7-c6` + `Qd8-c7-b6-d8`, `Nxd8`, `D8->B5`, `a2xb3` (vacates b8!), `Nb5-d6+`, `Ke8-d8` (`BQ=0`!), `ra8-b8`, `b3xc4`, `rb8-a8` LAST!
                    assert(rep == Move(E8, D8));
                    ok = ch.play_with_lift(BLACK, Move(C7, C6)) &&
                         ch.play_seq_for(BLACK, black_slider_3cyc(2)) &&
                         ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                         ch.walk_knight(WHITE, D8, B5) &&
                         exec_sac(ch, WHITE, Move(A2, B3), bb_sq(B5), B8);
                    if (ok && ch.pos().turn == BLACK) {
                        int bk = ch.pick_knight(BLACK);
                        ok = ch.walk_knight(BLACK, bk, (bk == G8) ? F6 : G8, bb_sq(B5) | bb_sq(B3));
                    }
                    if (ok && ch.pos().turn == WHITE) {
                        ch.push(Move(B5, D6));
                        ch.push(Move(E8, D8));
                        ok = ch.play_with_lift(BLACK, Move(A8, B8), bb_sq(D6)) &&
                             ch.walk_knight(BLACK, ch.pick_knight(BLACK), C4, bb_sq(D6) | bb_sq(B8) | bb_sq(B3));
                        if (ok && ch.pos().turn == WHITE) {
                            ch.push(Move(B3, C4));
                            ch.push(Move(B8, A8));
                            ok = (ch.pos().state_key() == z.state_key());
                        } else ok = false;
                    } else ok = false;
                }
                st.record("Q3-1(CE-P3-1a-Chk):Depth2", ok, "CE-P3-1a + Nb5d6+ -> " + rep.to_uci(), WHITE, g_o, BLACK, ch.history);
            }
        }
    }

    // --- CE-P3-1b: Regime II W1, qd8+bf8 dead, 28... c7-c6 ---
    {
        auto pref = parse_uci_seq(
            "b1a3 b8a6 a3c4 a6b8 c4a5 b8a6 a5c6 a6b8 c6d8 b8a6 d8e6 a6b8 e6f8 b8a6 f8e6 a6b8 "
            "e6d4 b8a6 d4b5 a6b8 b5a3 b8a6 a3b1 a6b8 b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 "
            "a2b3 f6g8 g1f3 g8f6 f3d4 f6g8 d4e6 f7e6 b1c3 g8f6 c3b1 f6e4 b1c3 e4d6 c3b1 d6b5 "
            "b1c3 b5a3 c3d5 a3c4 b3c4 e6d5 c4d5");
        Position u = replay_and_verify(WHITE, pref, true);
        assert(count_reversible_cr_moves(u, WHITE) == 0 && count_reversible_cr_moves(u, BLACK) == 0);
        std::vector<Move> g_v = pref; g_v.push_back(Move(C7, C6));
        Position v = u.push(Move(C7, C6));
        assert(!v.is_checkmate() && v.turn == WHITE);

        // Child 1 (`f2-f3`): Pre-Death `c7-c6 + Qd8 3-cycle + Nxd8 + Nxf8 + f2-f3` BEFORE `c4xd5`!
        {
            Position w = v.push(Move(F2, F3));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(F2, F3));
            Choreographer ch(BLACK);
            bool ok = ch.play_with_lift(BLACK, Move(C7, C6)) &&
                      ch.play_seq_for(BLACK, black_slider_3cyc(2)) &&
                      ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                      ch.walk_knight(WHITE, D8, F8, 0, false, true) &&
                      exec_sac(ch, WHITE, Move(A2, B3), 0, G8) &&
                      exec_sac(ch, BLACK, Move(F7, E6), 0, F8) &&
                      vacate_knight(ch, WHITE, G1, bb_sq(C4) | bb_sq(D5)) &&
                      vacate_knight(ch, BLACK, B8, bb_sq(C4) | bb_sq(D5)) &&
                      ch.play_with_lift(WHITE, Move(F2, F3)) &&
                      sync_double_death(ch, Move(B3, C4), Move(E6, D5));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(C4, D5)); ok = (ch.pos().state_key() == w.state_key()); }
            else ok = false;
            st.record("Q3-1(CE-P3-1b):Depth1-f2f3", ok, "CE-P3-1b + f2-f3", WHITE, g_o, BLACK, ch.history);
        }
        // Child 2 (`d5-d6`): `Qd8->b6` while knights alive, kill bf8+f7+WN1+BN1, step `WN2->e3`, `BN2->e5`, then `Ne3-c4, Ne5xc4, b3xc4, Qb6-c7, c4-c5, Qc7-d6, c5xQd6`!
        {
            Position w = v.push(Move(D5, D6));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(D5, D6));
            bool solved = false;
            Choreographer ch_win(BLACK);
            for (int extra_b = 0; extra_b <= 1 && !solved; ++extra_b) {
                Choreographer ch(BLACK);
                bool ok = ch.play_with_lift(BLACK, Move(C7, C6));
                if (ok && extra_b) ok = ch.play_seq_for(BLACK, black_slider_3cyc(2));
                if (ok) ok = ch.play_with_lift(BLACK, Move(D8, B6)) &&
                             ch.walk_knight(WHITE, G1, F8, bb_sq(B6), false, true) &&
                             ch.walk_knight(WHITE, F8, F7, bb_sq(B6), false, true) &&
                             ch.walk_knight(WHITE, F7, D5, bb_sq(B6)) &&
                             ch.walk_knight(BLACK, B8, D5, bb_sq(B6), false, true) &&
                             exec_sac(ch, WHITE, Move(A2, B3), bb_sq(B6), D5) &&
                             ch.walk_knight(WHITE, B1, E3, bb_sq(B6) | bb_sq(B3)) &&
                             ch.walk_knight(BLACK, ch.pick_knight(BLACK), E5, bb_sq(B6) | bb_sq(B3), false, false, bb_sq(E3));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(E3, C4));
                    ch.push(Move(E5, C4));
                    ch.push(Move(B3, C4));
                    ch.push(Move(B6, C7));
                    ch.push(Move(C4, C5));
                    ch.push(Move(C7, D6));
                    ch.push(Move(C5, D6));
                    if (ch.pos().state_key() == w.state_key()) { ch_win = std::move(ch); solved = true; }
                }
            }
            st.record("Q3-1(CE-P3-1b):Depth1-d5d6", solved, "CE-P3-1b + d5-d6 (c5xQd6!)", WHITE, g_o, BLACK, ch_win.history);
        }
        // Child 3 (`d5xc6`): `c7-c5, Nxc5, Qd8->c7` + `c4xd5, Qc7-c6, d5xc6`!
        {
            Position w = v.push(Move(D5, C6));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(D5, C6));
            bool solved = false;
            Choreographer ch_win(BLACK);
            for (int extra_b = 0; extra_b <= 1 && !solved; ++extra_b) {
                Choreographer ch(BLACK);
                bool ok = ch.play_with_lift(BLACK, Move(C7, C5)) &&
                          ch.walk_knight(WHITE, G1, C5, 0, false, true) && // kills c5 pawn!
                          ch.walk_knight(WHITE, C5, F8, 0, false, true);   // kills bf8!
                if (ok && extra_b) ok = ch.play_seq_for(BLACK, black_slider_3cyc(2));
                if (ok) ok = ch.play_with_lift(BLACK, Move(D8, C7), bb_sq(F8)) && // park Qd8 on c7!
                             exec_sac(ch, WHITE, Move(A2, B3), bb_sq(C7), G8) &&
                             exec_sac(ch, BLACK, Move(F7, E6), bb_sq(C7), F8) &&
                             vacate_knight(ch, WHITE, B1, bb_sq(C4) | bb_sq(D5) | bb_sq(C7), bb_sq(C7)) &&
                             vacate_knight(ch, BLACK, B8, bb_sq(C4) | bb_sq(D5) | bb_sq(C7), bb_sq(C7)) &&
                             sync_double_death(ch, Move(B3, C4), Move(E6, D5), bb_sq(C7));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(C4, D5));
                    ch.push(Move(C7, C6));
                    ch.push(Move(D5, C6)); // kills Qd8 on c6!
                    if (ch.pos().state_key() == w.state_key()) { ch_win = std::move(ch); solved = true; }
                }
            }
            st.record("Q3-1(CE-P3-1b):Depth1-d5xc6", solved, "CE-P3-1b + d5xc6 (d5xQc6!)", WHITE, g_o, BLACK, ch_win.history);
        }
    }

    // --- CE-P3-1c: Regime I, bf8 dead, a2xb3xc4, 18... g7-g6 ---
    {
        auto pref = parse_uci_seq(
            "g1f3 b8a6 f3d4 a6b8 d4e6 b8a6 e6f8 a6b8 f8e6 b8a6 e6d4 a6b8 d4f3 b8a6 f3g1 a6b8 "
            "b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4d6 "
            "a3b1 d6c4 b3c4");
        Position u = replay_and_verify(WHITE, pref, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0 && !u.has_piece(F8));
        std::vector<Move> g_v = pref; g_v.push_back(Move(G7, G6));
        Position v = u.push(Move(G7, G6));
        assert(!v.is_checkmate());

        // Depth-1: `e2-e3` via Pre-Death `g7-g6 + Bf8-g7-h6-f8` BEFORE `Nxf8`, then `b3xc4` LAST!
        {
            Position w = v.push(Move(E2, E3));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(E2, E3));
            Choreographer ch(BLACK);
            bool ok = ch.play_with_lift(BLACK, Move(G7, G6)) &&
                      ch.play_seq_for(BLACK, black_slider_3cyc(6)) &&
                      ch.walk_knight(WHITE, G1, F8, 0, false, true) &&
                      ch.walk_knight(WHITE, F8, G1) &&
                      ch.play_with_lift(WHITE, Move(E2, E3)) &&
                      exec_sac(ch, WHITE, Move(A2, B3), 0, B8) &&
                      park_home(ch, WHITE) &&
                      ch.walk_knight(BLACK, G8, C4, bb_sq(B3));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(B3, C4)); ok = (ch.pos().state_key() == w.state_key()); }
            else ok = false;
            st.record("Q3-1(CE-P3-1c):Depth1-e2e3", ok, "CE-P3-1c + e2-e3", WHITE, g_o, BLACK, ch.history);
        }
        // Depth-2 checking White child (`Ng1` on `e4`, playing `Ne4-f6+` with `qd8+bf8` BOTH dead -> `e7xf6` & `Ke8-f8`!)
        {
            Choreographer ch_u(BLACK);
            assert(ch_u.walk_knight(WHITE, B1, D8, 0, false, true));
            assert(ch_u.walk_knight(WHITE, D8, F8, 0, false, true));
            assert(ch_u.walk_knight(WHITE, F8, B1));
            assert(ch_u.walk_knight(WHITE, G1, E4));
            assert(exec_sac(ch_u, WHITE, Move(A2, B3), bb_sq(E4), B8));
            assert(ch_u.walk_knight(BLACK, G8, C4, bb_sq(B3) | bb_sq(E4)));
            assert(ch_u.pos().turn == WHITE);
            ch_u.push(Move(B3, C4));
            ch_u.push(Move(G7, G6));
            ch_u.push(Move(E4, F6)); // `Ne4-f6+` checking Ke8 with BOTH qd8 & bf8 dead!
            Position w_chk = replay_and_verify(BLACK, ch_u.history, true);
            assert(w_chk.in_check(BLACK) && !w_chk.is_checkmate());
            for (Move rep : {Move(E7, F6), Move(E8, F8)}) {
                assert(w_chk.is_legal(rep));
                Position z = w_chk.push(rep);
                std::vector<Move> g_o = ch_u.history; g_o.push_back(rep);
                Choreographer ch(WHITE);
                bool ok = false;
                if (rep == Move(E7, F6)) {
                    // `e7xf6` early + `Bf8-e7-d6-f8` (unobstructed!) BEFORE `Nxd8, Nxf8`, hold `g7-g6` LAST!
                    ok = ch.walk_knight(WHITE, G1, E4);
                    if (ok && ch.pos().turn == BLACK) ch.push(Move(B8, C6));
                    if (ok && ch.pos().turn == WHITE) {
                        ch.push(Move(E4, F6));
                        ch.push(Move(E7, F6));
                        if (ch.pos().has_piece(C6)) ok = ch.walk_knight(BLACK, C6, B8);
                        if (ok) ok = ch.play_seq_for(BLACK, black_slider_3cyc(4)) && // Bf8-e7-d6-f8!
                                     ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                                     ch.walk_knight(WHITE, D8, F8, 0, false, true) &&
                                     ch.walk_knight(WHITE, F8, B1) &&
                                     exec_sac(ch, WHITE, Move(A2, B3), 0, B8) &&
                                     park_home(ch, WHITE, 0, B1) &&
                                     ch.walk_knight(BLACK, G8, C4, bb_sq(B3));
                        if (ok && ch.pos().turn == WHITE) {
                            ch.push(Move(B3, C4));
                            ch.push(Move(G7, G6));
                            ok = (ch.pos().state_key() == z.state_key());
                        } else ok = false;
                    } else ok = false;
                } else {
                    // `Ke8-f8`: `g7-g6 + Bf8-g7-h6-f8`, `Nxd8, Nxf8`, `G1->E4`, `a2xb3` (vacates b8!), `Ne4-f6+`, `Ke8-f8`, `ra8-b8`, `b3xc4`, `rb8-a8` LAST!
                    ok = ch.play_with_lift(BLACK, Move(G7, G6)) &&
                         ch.play_seq_for(BLACK, black_slider_3cyc(6)) &&
                         ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                         ch.walk_knight(WHITE, D8, F8, 0, false, true) &&
                         ch.walk_knight(WHITE, F8, B1) &&
                         ch.walk_knight(WHITE, G1, E4) &&
                         exec_sac(ch, WHITE, Move(A2, B3), bb_sq(E4), B8);
                    if (ok && ch.pos().turn == BLACK) {
                        int bk = ch.pick_knight(BLACK);
                        ok = ch.walk_knight(BLACK, bk, (bk == G8) ? H6 : G8, bb_sq(E4) | bb_sq(B3));
                    }
                    if (ok && ch.pos().turn == WHITE) {
                        ch.push(Move(E4, F6));
                        ch.push(Move(E8, F8));
                        ok = ch.play_with_lift(BLACK, Move(A8, B8), bb_sq(F6)) &&
                             ch.walk_knight(BLACK, ch.pick_knight(BLACK), C4, bb_sq(F6) | bb_sq(B8) | bb_sq(B3));
                        if (ok && ch.pos().turn == WHITE) {
                            ch.push(Move(B3, C4));
                            ch.push(Move(B8, A8));
                            ok = (ch.pos().state_key() == z.state_key());
                        } else ok = false;
                    } else ok = false;
                }
                st.record("Q3-1(CE-P3-1c-Chk):Depth2", ok, "CE-P3-1c + Ne4f6+ -> " + rep.to_uci(), BLACK, g_o, WHITE, ch.history);
            }
        }
    }

    // --- CE-P3-1d: Piece-trapped `nb1@b1` (`a2-a3 + Nc3`), `qd8` dead, `17... c7-c6` ---
    {
        auto pref = parse_uci_seq(
            "g1f3 b8a6 f3d4 a6b8 d4c6 b8a6 c6d8 a6b8 d8c6 b8a6 c6d4 a6b8 d4f3 b8a6 f3g1 a6b8 "
            "b1c3 b8c6 g1f3 c6d4 f3g1 d4b5 g1f3 b5a3 f3g1 a3b1 a2a3 g8f6 g1f3 f6e4 f3g1 e4g3 h2g3");
        Position u = replay_and_verify(WHITE, pref, true);
        assert(count_reversible_cr_moves(u, BLACK) == 0 && !u.has_piece(D8));
        std::vector<Move> g_v = pref; g_v.push_back(Move(C7, C6));
        Position v = u.push(Move(C7, C6));
        assert(!v.is_checkmate());

        for (Move mw : {Move(A1, B1), Move(E2, E3), Move(G3, G4), Move(C3, D5)}) {
            assert(v.is_legal(mw));
            Position w = v.push(mw);
            std::vector<Move> g_o = g_v; g_o.push_back(mw);
            Choreographer ch(BLACK);
            bool ok = false;
            if (mw == Move(G3, G4)) {
                // X6b (`h2-h3, h3xg4`) flips parity with NO qd8 needed!
                ok = ch.walk_knight(WHITE, G1, D8, 0, false, true) &&
                     ch.walk_knight(WHITE, D8, G1) &&
                     ch.play_with_lift(BLACK, Move(C7, C6)) &&
                     ch.walk_knight(WHITE, B1, C3) &&
                     ch.walk_knight(BLACK, B8, B1, bb_sq(C3)) &&
                     ch.play_with_lift(WHITE, Move(A2, A3), bb_sq(C3) | bb_sq(B1)) &&
                     ch.play_with_lift(WHITE, Move(H2, H3), bb_sq(C3) | bb_sq(B1)) &&
                     ch.walk_knight(BLACK, G8, G4, bb_sq(C3) | bb_sq(B1) | bb_sq(H3));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(H3, G4)); ok = (ch.pos().state_key() == w.state_key()); }
                else ok = false;
            } else {
                // Pre-Death `c7-c6 + Qd8-c7-b6-d8` BEFORE `Nxd8`, execute `mw`, finish with `h2xg3` LAST!
                int wn1_dst = (mw == Move(C3, D5)) ? D5 : C3;
                ok = ch.play_with_lift(BLACK, Move(C7, C6)) &&
                     ch.play_seq_for(BLACK, black_slider_3cyc(2)) &&
                     ch.walk_knight(WHITE, G1, D8, 0, false, true) &&
                     ch.walk_knight(WHITE, D8, G1) &&
                     ch.walk_knight(WHITE, B1, wn1_dst) &&
                     ch.walk_knight(BLACK, B8, B1, bb_sq(wn1_dst));
                if (ok && mw == Move(A1, B1)) ok = ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(wn1_dst));
                uint64_t av = bb_sq(wn1_dst) | bb_sq(B1);
                if (ok) ok = ch.play_with_lift(WHITE, Move(A2, A3), av);
                if (ok && mw == Move(E2, E3)) ok = ch.play_with_lift(WHITE, Move(E2, E3), av);
                if (ok) ok = ch.walk_knight(BLACK, G8, G3, av | bb_sq(H2));
                if (ok && ch.pos().turn == WHITE) { ch.push(Move(H2, G3)); ok = (ch.pos().state_key() == w.state_key()); }
                else ok = false;
            }
            st.record("Q3-1(CE-P3-1d):Depth1", ok, "CE-P3-1d + " + mw.to_uci(), WHITE, g_o, BLACK, ch.history);
        }
    }

    // --- CE-P3-2a (`qd8` dead, `WN1@b6`, `15... c7xb6`) & CE-P3-2b (`bf8` dead, `WN1@h6`, `18... g7xh6`) ---
    {
        auto pref2a = parse_uci_seq(
            "b1a3 b8a6 a3c4 a6b8 c4a5 b8a6 a5c6 a6b8 c6d8 b8a6 d8c6 a6b8 c6b4 b8a6 b4d5 a6b8 "
            "d5b6 b8a6 g1f3 a6c5 f3g1 c5b3 a2b3 g8f6 g1f3 f6e4 f3g1 e4g3 h2g3");
        Position u2a = replay_and_verify(WHITE, pref2a, true);
        std::vector<Move> g_v = pref2a; g_v.push_back(Move(C7, B6));
        Position v = u2a.push(Move(C7, B6));
        assert(!v.is_checkmate());
        // Depth-1 (`e2-e3`): Pre-Death `c7xNb6` + perpendicular 5-cycle `Qd8-c7-c6-c5-c7-d8` BEFORE `Nxd8`!
        {
            Position w = v.push(Move(E2, E3));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(E2, E3));
            Choreographer ch(BLACK);
            std::vector<Move> q5 = {Move(D8, C7), Move(C7, C6), Move(C6, C5), Move(C5, C7), Move(C7, D8)};
            bool ok = ch.walk_knight(WHITE, B1, B6) &&
                      ch.play_with_lift(BLACK, Move(C7, B6), bb_sq(B6)) && // kills Nb1 on b6!
                      ch.play_seq_for(BLACK, q5) &&                         // Qd8 perpendicular 5-cycle!
                      ch.walk_knight(WHITE, G1, D8, 0, false, true) &&      // kills Qd8 AFTER 5-cycle!
                      ch.walk_knight(WHITE, D8, G1) &&
                      ch.play_with_lift(WHITE, Move(E2, E3)) &&
                      exec_sac(ch, WHITE, Move(A2, B3), 0, B8) &&
                      park_home(ch, WHITE, 0, G1) &&
                      ch.walk_knight(BLACK, G8, G3, bb_sq(H2));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(H2, G3)); ok = (ch.pos().state_key() == w.state_key()); }
            else ok = false;
            st.record("Q3-1(CE-P3-2a):Depth1-e2e3", ok, "CE-P3-2a + e2-e3 (Qd8 5-cyc!)", WHITE, g_o, BLACK, ch.history);
        }

        auto pref2b = parse_uci_seq(
            "g1f3 b8a6 f3d4 a6b8 d4e6 b8a6 e6f8 a6b8 f8e6 b8a6 e6d4 a6b8 d4f5 b8a6 f5h6 a6b8 "
            "b1a3 b8a6 a3b1 a6c5 b1a3 c5b3 a3b1 g8f6 a2b3 f6g8 b1a3 g8f6 a3b1 f6e4 b1a3 e4d6 "
            "a3b1 d6c4 b3c4");
        Position u2b = replay_and_verify(WHITE, pref2b, true);
        std::vector<Move> g_v2 = pref2b; g_v2.push_back(Move(G7, H6));
        Position v2 = u2b.push(Move(G7, H6));
        assert(!v2.is_checkmate());
        // Depth-1 (`e2-e3`): Pre-Death `g7xNh6` + perpendicular 5-cycle `Bf8-g7-f6-e5-g7-f8` BEFORE `Nxf8`!
        {
            Position w = v2.push(Move(E2, E3));
            std::vector<Move> g_o = g_v2; g_o.push_back(Move(E2, E3));
            Choreographer ch(BLACK);
            std::vector<Move> b5 = {Move(F8, G7), Move(G7, F6), Move(F6, E5), Move(E5, G7), Move(G7, F8)};
            bool ok = ch.walk_knight(WHITE, G1, H6) &&
                      ch.play_with_lift(BLACK, Move(G7, H6), bb_sq(H6)) && // kills Ng1 on h6!
                      ch.play_seq_for(BLACK, b5) &&                         // Bf8 perpendicular 5-cycle!
                      ch.walk_knight(WHITE, B1, F8, 0, false, true) &&      // kills Bf8 AFTER 5-cycle!
                      ch.walk_knight(WHITE, F8, B1) &&
                      ch.play_with_lift(WHITE, Move(E2, E3)) &&
                      exec_sac(ch, WHITE, Move(A2, B3), 0, B8) &&
                      park_home(ch, WHITE, 0, B1) &&
                      ch.walk_knight(BLACK, G8, C4, bb_sq(B3));
            if (ok && ch.pos().turn == WHITE) { ch.push(Move(B3, C4)); ok = (ch.pos().state_key() == w.state_key()); }
            else ok = false;
            st.record("Q3-1(CE-P3-2b):Depth1-e2e3", ok, "CE-P3-2b + e2-e3 (Bf8 5-cyc!)", WHITE, g_o, BLACK, ch.history);
        }
    }

    // --- Bonus Lifting Check we caught ourselves: Regime-II W1, push6=1, bp={a7-a6}, `bf8` DEAD, `e7-e5` (Depth-0 B1!) ---
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true));
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), bb_sq(F8), G8));
        assert(exec_sac(ch_u, BLACK, Move(F7, E6), 0, F8));
        assert(vacate_knight(ch_u, WHITE, B1, bb_sq(C4) | bb_sq(D5)));
        assert(vacate_knight(ch_u, BLACK, B8, bb_sq(C4) | bb_sq(D5)));
        assert(sync_double_death(ch_u, Move(B3, C4), Move(E6, D5)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(C4, D5));
        ch_u.push(Move(A7, A6));
        ch_u.push(Move(D5, D6));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        Move e(E7, E5);
        Position v = u.push(e);
        std::vector<Move> g_o = ch_u.history; g_o.push_back(e);

        // Depth-0 (B1) WITHOUT bf8: play `a7-a6` early, `sync_double_death(b3xc4, e6xd5)`, then `c4xd5, e7-e6, d5-d6, e6-e5`!
        Choreographer ch(BLACK);
        bool ok = ch.walk_knight(WHITE, G1, F8, 0, false, true) &&
                  exec_sac(ch, WHITE, Move(A2, B3), bb_sq(F8), G8) &&
                  exec_sac(ch, BLACK, Move(F7, E6), 0, F8) &&
                  vacate_knight(ch, WHITE, B1, bb_sq(C4) | bb_sq(D5)) &&
                  vacate_knight(ch, BLACK, B8, bb_sq(C4) | bb_sq(D5)) &&
                  ch.play_with_lift(BLACK, Move(A7, A6)) &&
                  sync_double_death(ch, Move(B3, C4), Move(E6, D5));
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(C4, D5));
            ch.push(Move(E7, E6));
            ch.push(Move(D5, D6));
            ch.push(Move(E6, E5));
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("Q3-1(W1-bf8dead-e7e5):Depth0-B1", ok, "W1 push6=1 bf8-dead e7-e5 (B1!)", WHITE, g_o, BLACK, ch.history);
    }

    // --- R2-2 (`CE-R2-P3-2`): 2-Knight Depth-1 Checkmates Inside Dead-Slider `(B3-2)` -> Direct Depth-1 `(B1)` Exit Edges into P! ---
    // 1. `Nb5-c7#` (`qd8` dead, `WN2@e6`, `c7-c6` -> `Nb5-c7#`): opposite starter holds `Qd8-c7` (1 move = ODD!) + `Nb5xQc7#`!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, B1, D8, 0, false, true)); // kills qd8!
        assert(ch_u.walk_knight(WHITE, D8, B5));
        assert(ch_u.walk_knight(WHITE, G1, E6, bb_sq(B5)));      // guards d8!
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, B8, bb_sq(B5) | bb_sq(E6)));
        assert(ch_u.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(B5) | bb_sq(E6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3)); // kills BN2 (`|B_N|=0`, `b_rev=0`!)
        ch_u.push(Move(C7, C6)); // dead-slider X3a (`v` in U!)
        ch_u.push(Move(B5, C7)); // Depth-1 CHECKMATE `Nb5-c7#`!
        Position w = replay_and_verify(WHITE, ch_u.history, true);
        assert(w.is_checkmate());
        assert(w.fen().find("r1b1kb1r/ppNppppp/2p1N3/8/8/1P4P1/1PPPPPP1/R1BQKB1R b KQkq -") == 0);

        Choreographer ch2(BLACK);
        bool ok = ch2.play_with_lift(BLACK, Move(C7, C6)) &&
                  ch2.walk_knight(WHITE, B1, B5) &&
                  ch2.walk_knight(WHITE, G1, E6, bb_sq(B5)) &&
                  exec_sac(ch2, WHITE, Move(A2, B3), 0, B8, bb_sq(B5) | bb_sq(E6)) &&
                  ch2.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(B5) | bb_sq(E6));
        if (ok && ch2.pos().turn == WHITE) {
            ch2.push(Move(H2, G3)); // kills BN2, stm=BLACK
            ch2.push(Move(D8, C7)); // 1-move Qd8-c7 flips parity, stm=WHITE!
            ch2.push(Move(B5, C7)); // Nb5xQc7# CHECKMATE!
            ok = (ch2.pos().state_key() == w.state_key());
        } else ok = false;
        st.record("Q3-1(CE-R2-P3-2):Depth1-Mate", ok, "CE-R2-P3-2 Nb5-c7# (Qd8-c7 + Nb5xQc7#)", WHITE, ch_u.history, BLACK, ch2.history);
    }

    // 2. `Nf5-g7#` (`bf8` dead, `WN2@e6`, `g7-g6` -> `Nf5-g7#`): opposite starter holds `Bf8-g7` + `Nf5xBg7#`!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true)); // kills bf8!
        assert(ch_u.walk_knight(WHITE, F8, F5));
        assert(ch_u.walk_knight(WHITE, B1, E6, bb_sq(F5)));      // guards f8/d8!
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, B8, bb_sq(F5) | bb_sq(E6)));
        assert(ch_u.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(F5) | bb_sq(E6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        ch_u.push(Move(G7, G6));
        ch_u.push(Move(F5, G7)); // Depth-1 CHECKMATE `Nf5-g7#`!
        Position w = replay_and_verify(WHITE, ch_u.history, true);
        assert(w.is_checkmate());

        Choreographer ch2(BLACK);
        bool ok = ch2.play_with_lift(BLACK, Move(G7, G6)) &&
                  ch2.walk_knight(WHITE, G1, F5) &&
                  ch2.walk_knight(WHITE, B1, E6, bb_sq(F5)) &&
                  exec_sac(ch2, WHITE, Move(A2, B3), 0, B8, bb_sq(F5) | bb_sq(E6)) &&
                  ch2.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(F5) | bb_sq(E6));
        if (ok && ch2.pos().turn == WHITE) {
            ch2.push(Move(H2, G3));
            ch2.push(Move(F8, G7)); // 1-move Bf8-g7 flips parity!
            ch2.push(Move(F5, G7)); // Nf5xBg7# CHECKMATE!
            ok = (ch2.pos().state_key() == w.state_key());
        } else ok = false;
        st.record("Q3-1(CE-R2-P3-2):Depth1-Mate", ok, "CE-R2-P3-2 Nf5-g7# (Bf8-g7 + Nf5xBg7#)", WHITE, ch_u.history, BLACK, ch2.history);
    }

    // 3. `Nf5xg7#` (`qd8+bf8` BOTH dead, `WN2@e6`, `c7-c6` -> `Nf5xg7#`): `g7-g6 + Nxg6` (+1 B!) + quiet `Nf5-g7#`!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true)); // kills bf8
        assert(ch_u.walk_knight(WHITE, F8, D8, 0, false, true)); // kills qd8
        assert(ch_u.walk_knight(WHITE, D8, F5));
        assert(ch_u.walk_knight(WHITE, B1, E6, bb_sq(F5)));
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, B8, bb_sq(F5) | bb_sq(E6)));
        assert(ch_u.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(F5) | bb_sq(E6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        ch_u.push(Move(C7, C6));
        ch_u.push(Move(F5, G7)); // Depth-1 CHECKMATE `Nf5xg7#`!
        Position w = replay_and_verify(WHITE, ch_u.history, true);
        assert(w.is_checkmate());

        Choreographer ch3(BLACK);
        bool ok = ch3.play_with_lift(BLACK, Move(G7, G6)) &&
                  ch3.walk_knight(WHITE, G1, G6, 0, false, true) && // kills g7 pawn on g6 (+1 B move flipped parity!)
                  ch3.walk_knight(WHITE, G6, F8, 0, false, true) && // kills bf8
                  ch3.walk_knight(WHITE, F8, D8, 0, false, true) && // kills qd8
                  ch3.walk_knight(WHITE, D8, F5) &&
                  ch3.walk_knight(WHITE, B1, E6, bb_sq(F5)) &&
                  exec_sac(ch3, WHITE, Move(A2, B3), 0, B8, bb_sq(F5) | bb_sq(E6)) &&
                  ch3.walk_knight(BLACK, G8, G3, bb_sq(H2), false, false, bb_sq(F5) | bb_sq(E6));
        if (ok && ch3.pos().turn == WHITE) {
            ch3.push(Move(H2, G3));
            ch3.push(Move(C7, C6));
            ch3.push(Move(F5, G7)); // quiet `Nf5-g7#` CHECKMATE on empty g7!
            ok = (ch3.pos().state_key() == w.state_key());
        } else ok = false;
        st.record("Q3-1(CE-R2-P3-2):Depth1-Mate", ok, "CE-R2-P3-2 Nf5xg7# (g7-g6 + Nxg6 + Nf5-g7#)", WHITE, ch_u.history, BLACK, ch3.history);
    }
}

// ============================================================================
// SUITE Q3-2: SEALED-CORNER LAST-SHUTTLE-CAPTURE `(B3-6)` POCKETS
//   Exact Q3 Counterexamples: CE-P3-3a, CE-P3-3b, CE-P3-5a, CE-P3-5b, CE-R2-P3-1
//   + EXHAUSTIVE Guard-G2-Clean Zero-Mate Sweep over ALL 3 `(B3-6)` pockets!
// ============================================================================
static void run_suite_q3_2(RemStats& st) {
    std::cout << "\n=== SUITE Q3-2: CE-P3-3a/3b & CE-P3-5a/5b (UNIFIED (B3-6) POCKETS + ZERO-MATE SWEEP) ===\n";

    // --- CE-P3-3a: `G3-Seal(a1)` + `12. b3xc4` (`X6d`) ---
    {
        auto pref = parse_uci_seq(
            "b1c3 g8f6 a1b1 f6g8 c3a4 g8f6 a4c5 f6g8 c5b3 g8f6 b3a1 f6e4 g1f3 e4c5 "
            "f3g1 c5b3 a2b3 b8c6 g1f3 c6a5 f3g1 a5c4");
        Position u = replay_and_verify(WHITE, pref, true);
        std::vector<Move> g_v = pref; g_v.push_back(Move(B3, C4));
        Position v = u.push(Move(B3, C4));
        assert(v.fen().find("r1bqkb1r/pppppppp/8/8/2P5/8/1PPPPPPP/NRBQKBNR b Kkq -") == 0);
        assert(!v.is_checkmate());

        // Depth 2: `v + a7-a6 + Na1-b3` (actual unseal step -> IN P via `Ra1-a2-a3-a1`!)
        {
            Position tgt = v.push(Move(A7, A6)).push(Move(A1, B3));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(A7, A6)); g_o.push_back(Move(A1, B3));
            Choreographer ch(BLACK);
            bool ok = exec_sac(ch, WHITE, Move(A2, B3), 0, G8) &&
                      ch.play_seq_for(WHITE, {Move(A1, A2), Move(A2, A3), Move(A3, A1)}) &&
                      ch.walk_knight(WHITE, B1, C5) &&
                      ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C5)) &&
                      ch.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(B3) | bb_sq(C5));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(B3, C4));
                ch.push(Move(A7, A6));
                ch.push(Move(C5, B3));
                ok = (ch.pos().state_key() == tgt.state_key());
            } else ok = false;
            st.record("Q3-2(CE-P3-3a):Depth2-Na1b3", ok, "CE-P3-3a + a7a6 + Na1-b3", WHITE, g_o, BLACK, ch.history);
        }
        // Depth 4 (`stm = B`): `v + a7a6 + Ng1f3 + f7f6 + Nf3g1` (2 B pushes + W move -> IN P!)
        {
            Position tgt = v.push(Move(A7, A6)).push(Move(G1, F3)).push(Move(F7, F6)).push(Move(F3, G1));
            std::vector<Move> g_o = g_v;
            g_o.push_back(Move(A7, A6)); g_o.push_back(Move(G1, F3));
            g_o.push_back(Move(F7, F6)); g_o.push_back(Move(F3, G1));
            Choreographer ch(BLACK);
            bool ok = exec_sac(ch, WHITE, Move(A2, B3), 0, G8) &&
                      ch.play_seq_for(WHITE, {Move(A1, A2), Move(A2, A3), Move(A3, A1)}) &&
                      ch.walk_knight(WHITE, B1, C5) &&
                      ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C5)) &&
                      ch.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(B3) | bb_sq(C5));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(B3, C4));
                ch.push(Move(A7, A6));
                ch.push(Move(C5, B3));
                ch.push(Move(F7, F6));
                ch.push(Move(B3, A1));
                ok = (ch.pos().state_key() == tgt.state_key());
            } else ok = false;
            st.record("Q3-2(CE-P3-3a):Depth4-stmB", ok, "CE-P3-3a Depth 4 (2 B pushes + W move)", WHITE, g_o, BLACK, ch.history);
        }
        // 3 Black pushes at `stm = W` (`+ h7h6`):
        {
            Position tgt = v.push(Move(A7, A6)).push(Move(G1, F3)).push(Move(F7, F6)).push(Move(F3, G1)).push(Move(H7, H6));
            std::vector<Move> g_o = g_v;
            g_o.push_back(Move(A7, A6)); g_o.push_back(Move(G1, F3));
            g_o.push_back(Move(F7, F6)); g_o.push_back(Move(F3, G1)); g_o.push_back(Move(H7, H6));
            Choreographer ch(BLACK);
            bool ok = exec_sac(ch, WHITE, Move(A2, B3), 0, G8) &&
                      ch.play_seq_for(WHITE, {Move(A1, A2), Move(A2, A3), Move(A3, A1)}) &&
                      ch.walk_knight(WHITE, B1, C5) &&
                      ch.play_with_lift(WHITE, Move(A1, B1), bb_sq(C5)) &&
                      ch.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(B3) | bb_sq(C5));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(B3, C4)); ch.push(Move(A7, A6)); ch.push(Move(C5, B3));
                ch.push(Move(F7, F6)); ch.push(Move(B3, A1)); ch.push(Move(H7, H6));
                ok = (ch.pos().state_key() == tgt.state_key());
            } else ok = false;
            st.record("Q3-2(CE-P3-3a):3BlackPushes-stmW", ok, "CE-P3-3a 3 B pushes (stm=W)", WHITE, g_o, BLACK, ch.history);
        }
    }

    // --- CE-P3-3b: `G3-Seal(h1)` + `16. g3xf4` (`X6d`) ---
    {
        auto pref = parse_uci_seq(
            "g1f3 b8a6 h1g1 a6b8 f3d4 b8a6 d4f5 a6b8 f5g3 b8a6 g3h1 a6b8 b1a3 g8f6 a3b1 f6e4 "
            "b1a3 e4g3 a3b1 b8a6 h2g3 a6b8 b1a3 b8a6 a3b1 a6b4 b1a3 b4d5 a3b1 d5f4");
        Position u = replay_and_verify(WHITE, pref, true);
        std::vector<Move> g_v = pref; g_v.push_back(Move(G3, F4));
        Position v = u.push(Move(G3, F4));
        assert(v.fen().find("r1bqkb1r/pppppppp/8/8/5P2/8/PPPPPPP1/RNBQKBRN b Qkq -") == 0);
        assert(!v.is_checkmate());

        // Depth 2: `v + a7-a6 + Nh1-g3`
        {
            Position tgt = v.push(Move(A7, A6)).push(Move(H1, G3));
            std::vector<Move> g_o = g_v; g_o.push_back(Move(A7, A6)); g_o.push_back(Move(H1, G3));
            Choreographer ch(BLACK);
            bool ok = exec_sac(ch, WHITE, Move(H2, G3), 0, G8) &&
                      ch.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                      ch.walk_knight(WHITE, G1, E4) &&
                      ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(E4)) &&
                      ch.walk_knight(BLACK, B8, F4, bb_sq(G1) | bb_sq(G3) | bb_sq(E4));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(G3, F4)); ch.push(Move(A7, A6)); ch.push(Move(E4, G3));
                ok = (ch.pos().state_key() == tgt.state_key());
            } else ok = false;
            st.record("Q3-2(CE-P3-3b):Depth2-Nh1g3", ok, "CE-P3-3b + a7a6 + Nh1-g3", WHITE, g_o, BLACK, ch.history);
        }
        // Depth 4 (`stm = B`): `v + a7a6 + Nb1c3 + f7f6 + Nc3b1`
        {
            Position tgt = v.push(Move(A7, A6)).push(Move(B1, C3)).push(Move(F7, F6)).push(Move(C3, B1));
            std::vector<Move> g_o = g_v;
            g_o.push_back(Move(A7, A6)); g_o.push_back(Move(B1, C3));
            g_o.push_back(Move(F7, F6)); g_o.push_back(Move(C3, B1));
            Choreographer ch(BLACK);
            bool ok = exec_sac(ch, WHITE, Move(H2, G3), 0, G8) &&
                      ch.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                      ch.walk_knight(WHITE, G1, E4) &&
                      ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(E4)) &&
                      ch.walk_knight(BLACK, B8, F4, bb_sq(G1) | bb_sq(G3) | bb_sq(E4));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(G3, F4)); ch.push(Move(A7, A6)); ch.push(Move(E4, G3));
                ch.push(Move(F7, F6)); ch.push(Move(G3, H1));
                ok = (ch.pos().state_key() == tgt.state_key());
            } else ok = false;
            st.record("Q3-2(CE-P3-3b):Depth4-stmB", ok, "CE-P3-3b Depth 4 (2 B pushes + W move)", WHITE, g_o, BLACK, ch.history);
        }
    }

    // --- CE-P3-5a (`v_{starve-X8c}` Depth 5 checking ply-4!) & CE-P3-5b (`v_x8c_noQ + c7-c6` -> Depth 2!) ---
    {
        // CE-P3-5b: `qd8` dead + `v_{starve-X8c}` + `c7-c6` (stays in U at Depth 1!), then Depth-2 White moves (`Nb1-c3`, `Nh1-f2`)!
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, B1, D8, 0, false, true)); // kills qd8!
        assert(ch_u.walk_knight(WHITE, D8, B1));
        assert(ch_u.walk_knight(WHITE, G1, F3));
        assert(ch_u.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
        assert(ch_u.walk_knight(WHITE, F3, H1, bb_sq(G1)));
        assert(exec_sac(ch_u, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8));
        assert(ch_u.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(F2, E3));
        Position v_noQ = replay_and_verify(WHITE, ch_u.history, true);
        assert(v_noQ.fen().find("r1b1kb1r/pppppppp/8/8/8/4P1P1/PPPPP1P1/RNBQKBRN b Qkq -") == 0);
        std::vector<Move> g_5b = ch_u.history; g_5b.push_back(Move(C7, C6));
        Position v_5b = v_noQ.push(Move(C7, C6));
        assert(!v_5b.is_checkmate());

        // Depth 2 from `v_noQ` (`v_5b + Nb1-c3` and `v_5b + Nh1-f2`): Pre-Death `c7-c6 + Qd8 3-cycle` BEFORE `Nxd8`!
        for (Move mw : {Move(B1, C3), Move(H1, F2)}) {
            Position w = v_5b.push(mw);
            std::vector<Move> g_o = g_5b; g_o.push_back(mw);
            Choreographer ch(BLACK);
            bool ok = false;
            if (mw == Move(H1, F2)) {
                // `Rh1-h2-h3-h1` + `f2xe3, c7-c6, Nd3-f2` (doesn't even need Qd8!)
                ok = ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                     ch.walk_knight(WHITE, D8, B1) &&
                     exec_sac(ch, WHITE, Move(H2, G3), 0, G8) &&
                     ch.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                     ch.walk_knight(WHITE, G1, D3) &&
                     ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(D3)) &&
                     ch.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(D3) | bb_sq(F2));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(F2, E3)); ch.push(Move(C7, C6)); ch.push(Move(D3, F2));
                    ok = (ch.pos().state_key() == w.state_key());
                } else ok = false;
            } else {
                // `Nb1-c3`: Pre-Death `c7-c6 + Qd8-c7-b6-d8` BEFORE `Nxd8`, then seal `Nh1@h1+Rg1`, `h2xg3`, `Nb1->c3`, `f2xe3` LAST!
                ok = ch.play_with_lift(BLACK, Move(C7, C6)) &&
                     ch.play_seq_for(BLACK, black_slider_3cyc(2)) &&
                     ch.walk_knight(WHITE, B1, D8, 0, false, true) &&
                     ch.walk_knight(WHITE, D8, C3) &&
                     ch.walk_knight(WHITE, G1, F3, bb_sq(C3)) &&
                     ch.play_with_lift(WHITE, Move(H1, G1), bb_sq(C3) | bb_sq(F3)) &&
                     ch.walk_knight(WHITE, F3, H1, bb_sq(C3) | bb_sq(G1)) &&
                     exec_sac(ch, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8, bb_sq(C3)) &&
                     ch.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2), false, false, bb_sq(C3));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(F2, E3));
                    ok = (ch.pos().state_key() == w.state_key());
                } else ok = false;
            }
            st.record("Q3-2(CE-P3-5b):Depth2", ok, "CE-P3-5b + " + mw.to_uci(), WHITE, g_o, BLACK, ch.history);
        }

        // Q2 Round-2 Sync (`(B3-6)`): White's 2nd knight plugs `f2` (`Ng4-f2`, blocking `Nh1`'s sole re-entry!)
        // On `v_{starve-X8c}` (alive `qd8`), if White plays `Nb1->d3->f2` during Black's 2 outer pushes (`a7-a6, f7-f6`),
        // `Nf2` plugs `f2` at Depth 4 (`stm = B`); Black's 3rd outer push `h7-h6` (Depth 5, `stm = W`) followed by
        // `Nf2-d3` (or `h2/a2/Ra1` vacating `f2`) closes at Depth 6 (`(B3-6)`) — AND note if `Nb1` parks on `f2` at Depth 4,
        // even `v_x8c + a7a6 + Nb1d3 + f7f6 + Nd3f2` (Depth 4, `Nf2` on `f2`, `Nh1` on `h1`!) ALREADY closes via
        // swapping knight identities (`Ng1->f2` + `Nb1->h1`? No, `Nh1` needs `f2` empty to enter `h1`, so `f2` MUST be vacated first ->
        // Depth 5 `h7-h6` + Depth 6 `Nf2->d3` OR vacating `f2` after `f7-f6` closes at Depth 6 (`(B3-6)`)!)!
        {
            Choreographer ch_6b(WHITE);
            assert(ch_6b.walk_knight(WHITE, G1, F3));
            assert(ch_6b.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
            assert(ch_6b.walk_knight(WHITE, F3, H1, bb_sq(G1)));
            assert(ch_6b.walk_knight(WHITE, B1, D3, bb_sq(G1) | bb_sq(H1))); // 2nd W knight starts on d3 (1 hop from f2!)
            assert(exec_sac(ch_6b, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8, bb_sq(D3)));
            assert(ch_6b.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2), false, false, bb_sq(D3)));
            assert(ch_6b.pos().turn == WHITE);
            ch_6b.push(Move(F2, E3)); // Depth 0: v_{starve-X8c} (Nd3 ready to plug f2!)
            ch_6b.push(Move(A7, A6)); // Depth 1
            ch_6b.push(Move(D3, F2)); // Depth 2: White plugs `f2` with `Nd3-f2`! (`Nh1` temporarily blocked!)
            ch_6b.push(Move(F7, F6)); // Depth 3
            ch_6b.push(Move(F2, D3)); // Depth 4: `Nf2-d3` vacates `f2`! (`stm=B` -> ALREADY IN P at Depth 4!)
            Position tgt6 = replay_and_verify(WHITE, ch_6b.history, true);
            // Wait: what if Depth 4 is `a2-a3` (keeping `Nf2` plugging `f2`!), Depth 5 is `h7-h6`, Depth 6 is `Nf2-d3`?
            // Even better: verify `Depth 4` WITH `Nf2` STILL ON `f2` (`a2-a3` at Depth 4 -> Depth 5 `h7-h6` -> Depth 6 `Nf2-d3`!)
            std::vector<Move> g_6 = ch_6b.history;
            g_6.pop_back(); // back to Depth 3 (`f7-f6`, `Nf2` plugging `f2`!)
            g_6.push_back(Move(A2, A3)); // Depth 4: `Nf2` STILL plugging `f2`!
            g_6.push_back(Move(H7, H6)); // Depth 5: 3rd Black push (`Nf2` STILL plugging `f2`!)
            g_6.push_back(Move(F2, D3)); // Depth 6: vacates `f2` (or any Depth-6 move!) -> IN P!
            Position tgt_d6 = replay_and_verify(WHITE, g_6, true);
            (void)tgt6;
            // Close Depth 6 from BLACK (`!WHITE`) via `Rh1-h2-h3-h1` + `f2xe3, a7a6, G4-f2, f7f6, Nf2-h1`!
            // (Keep `B1` on `d3` before `f2xe3`, `G1` steps `g4 -> f2 -> h1`, and `a2-a3` & `h7-h6` play BEFORE `f2xe3`!)
            Choreographer ch6_alt(BLACK);
            bool ok6 = exec_sac(ch6_alt, WHITE, Move(H2, G3), 0, G8) &&
                       ch6_alt.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                       ch6_alt.walk_knight(WHITE, G1, G4) &&
                       ch6_alt.play_with_lift(WHITE, Move(H1, G1), bb_sq(G4)) &&
                       ch6_alt.walk_knight(WHITE, B1, D3, bb_sq(G1) | bb_sq(G4)) &&
                       ch6_alt.play_with_lift(WHITE, Move(A2, A3), bb_sq(G1) | bb_sq(G4) | bb_sq(D3)) &&
                       ch6_alt.play_with_lift(BLACK, Move(H7, H6), bb_sq(G1) | bb_sq(G4) | bb_sq(D3)) &&
                       ch6_alt.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(F2), false, false, bb_sq(G4) | bb_sq(D3));
            if (ok6 && ch6_alt.pos().turn == WHITE) {
                ch6_alt.push(Move(F2, E3));
                ch6_alt.push(Move(A7, A6));
                ch6_alt.push(Move(G4, F2));
                ch6_alt.push(Move(F7, F6));
                ch6_alt.push(Move(F2, H1));
                ok6 = (ch6_alt.pos().state_key() == tgt_d6.state_key());
            } else ok6 = false;
            st.record("Q3-2(v_starve-X8c-Q2Sync):Depth6-PlugF2", ok6, "v_starve-X8c Depth 6 (Nf2 plugs f2!)", WHITE, g_6, BLACK, ch6_alt.history);
        }

        // CE-P3-5a explicit Depth-5 checking ply-4 (`v_{starve-X8c}` + `a7-a6` + `Nc3-d5` + `f7-f6` + `Nd5xf6+` -> EVERY legal reply `e7xf6`, `g7xf6`!)
        {
            Choreographer ch_c2(BLACK);
            assert(ch_c2.walk_knight(WHITE, G1, F3));
            assert(ch_c2.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
            assert(ch_c2.walk_knight(WHITE, F3, H1, bb_sq(G1)));
            assert(ch_c2.walk_knight(WHITE, B1, C3, bb_sq(G1) | bb_sq(H1)));
            assert(exec_sac(ch_c2, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8, bb_sq(C3)));
            assert(ch_c2.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2), false, false, bb_sq(C3)));
            assert(ch_c2.pos().turn == WHITE);
            ch_c2.push(Move(F2, E3)); // Depth 0: v_{starve-X8c} (Nc3 ready)
            ch_c2.push(Move(A7, A6)); // Depth 1
            ch_c2.push(Move(C3, D5)); // Depth 2
            ch_c2.push(Move(F7, F6)); // Depth 3
            ch_c2.push(Move(D5, F6)); // Depth 4: CHECKING ply-4 (`Nd5xf6+`!)
            Position w_chk = replay_and_verify(BLACK, ch_c2.history, true);
            assert(w_chk.in_check(BLACK) && !w_chk.is_checkmate());
            auto reps = w_chk.legal_moves(false);
            assert(reps.size() == 3); // exact legal replies: `e7xf6`, `g7xf6`, and `Ke8-f7`!
            for (Move rep : reps) {
                Position z = w_chk.push(rep);
                std::vector<Move> g_o = ch_c2.history; g_o.push_back(rep);
                // Unified Pre-Seal `Rh1-h2-h3-h1` + 8-ply finale for ALL 3 replies (`e7xf6`, `g7xf6`, `Ke8-f7`)!
                // After `rep` opens `e7`/`g7` (unlocking `Bf8`) or drops `BQ=0` (`Ke8-f7`, unlocking `Ra8`),
                // Black's newly unlocked slider/rook shuttles cleanly during `Ng4-f2-h1`!
                Move b_out = (rep == Move(E7, F6)) ? Move(F8, E7)
                           : (rep == Move(G7, F6)) ? Move(F8, G7)
                                                   : Move(A8, B8);
                Move b_in(b_out.to, b_out.from);
                Choreographer ch3(WHITE);
                bool ok = exec_sac(ch3, WHITE, Move(H2, G3), 0, G8) &&
                          ch3.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                          ch3.walk_knight(WHITE, G1, G4) &&
                          ch3.play_with_lift(WHITE, Move(H1, G1), bb_sq(G4)) &&
                          ch3.walk_knight(WHITE, B1, D5, bb_sq(G1) | bb_sq(G4)) &&
                          ch3.play_with_lift(BLACK, Move(F7, F6), bb_sq(G1)) &&
                          ch3.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(F2), false, false, bb_sq(G4) | bb_sq(D5));
                if (ok && ch3.pos().turn == WHITE) {
                    ch3.push(Move(F2, E3));
                    ch3.push(Move(A7, A6));
                    ch3.push(Move(D5, F6));
                    ch3.push(rep);
                    ch3.push(Move(G4, F2));
                    ch3.push(b_out);
                    ch3.push(Move(F2, H1));
                    ch3.push(b_in);
                    ok = (ch3.pos().state_key() == z.state_key());
                } else ok = false;
                st.record("Q3-2(CE-P3-5a):Depth5-ChkPly4", ok, "CE-P3-5a Depth 5 checking ply-4 -> " + rep.to_uci(), BLACK, g_o, WHITE, ch3.history);
            }
        }

        // Q2 Round-2 Sync on CE-P3-3a (`G3-Seal(a1)+b3xc4`): White's 2nd knight plugs `b3` (`Nd4-b3`) -> closes at Depth 6 (`(B3-6)`)!
        {
            Choreographer ch_a6(WHITE);
            assert(ch_a6.walk_knight(WHITE, B1, C3));
            assert(ch_a6.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)));
            assert(ch_a6.walk_knight(WHITE, C3, A1, bb_sq(B1)));
            assert(ch_a6.walk_knight(WHITE, G1, D4, bb_sq(B1) | bb_sq(A1))); // 1 hop from b3!
            assert(exec_sac(ch_a6, WHITE, Move(A2, B3), bb_sq(B1) | bb_sq(A1), G8, bb_sq(D4)));
            assert(ch_a6.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(A1) | bb_sq(B3), false, false, bb_sq(D4)));
            assert(ch_a6.pos().turn == WHITE);
            ch_a6.push(Move(B3, C4)); // Depth 0: CE-P3-3a (Nd4 ready to plug b3!)
            ch_a6.push(Move(A7, A6)); // Depth 1
            ch_a6.push(Move(D4, B3)); // Depth 2: White plugs `b3` with `Nd4-b3`! (`Na1` blocked!)
            ch_a6.push(Move(F7, F6)); // Depth 3
            ch_a6.push(Move(H2, H3)); // Depth 4: `Nb3` STILL plugging `b3`!
            ch_a6.push(Move(H7, H6)); // Depth 5: 3rd Black outer push (`Nb3` STILL plugging `b3`!)
            ch_a6.push(Move(B3, D4)); // Depth 6: vacates `b3` -> IN P!
            Position tgt_a6 = replay_and_verify(WHITE, ch_a6.history, true);
            Choreographer ch_a6_alt(BLACK);
            bool oka = exec_sac(ch_a6_alt, WHITE, Move(A2, B3), 0, G8) &&
                       ch_a6_alt.play_seq_for(WHITE, {Move(A1, A2), Move(A2, A3), Move(A3, A1)}) &&
                       ch_a6_alt.play_with_lift(WHITE, Move(H2, H3)) &&
                       ch_a6_alt.play_with_lift(BLACK, Move(H7, H6)) &&
                       ch_a6_alt.walk_knight(WHITE, B1, C5) &&
                       ch_a6_alt.play_with_lift(WHITE, Move(A1, B1), bb_sq(C5)) &&
                       ch_a6_alt.walk_knight(WHITE, G1, D4, bb_sq(B1) | bb_sq(C5)) &&
                       ch_a6_alt.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(B3), false, false, bb_sq(C5) | bb_sq(D4));
            if (oka && ch_a6_alt.pos().turn == WHITE) {
                ch_a6_alt.push(Move(B3, C4));
                ch_a6_alt.push(Move(A7, A6));
                ch_a6_alt.push(Move(C5, B3));
                ch_a6_alt.push(Move(F7, F6));
                ch_a6_alt.push(Move(B3, A1));
                oka = (ch_a6_alt.pos().state_key() == tgt_a6.state_key());
            } else oka = false;
            st.record("Q3-2(CE-P3-3a-Q2Sync):Depth6-PlugB3", oka, "CE-P3-3a Depth 6 (Nb3 plugs b3!)", WHITE, ch_a6.history, BLACK, ch_a6_alt.history);
        }

        // R2-1 (`CE-R2-P3-1`): `CE-P3-3a` (`G3-Seal(a1)+b3xc4`) + dead dark-squared `bf8` + `g7-g6` + `Nd4-b3` plug
        // Stays in U at Depth 2 (`Nd4-b3`) AND Depth 3 (`a7-a6`), closes cleanly inside `(B3-6)` at **Depth 4** (`+ h2-h3`)!
        {
            Choreographer ch_r(WHITE);
            assert(ch_r.walk_knight(WHITE, G1, F8, 0, false, true)); // kills dark-squared bf8!
            assert(ch_r.walk_knight(WHITE, F8, D4));
            assert(ch_r.walk_knight(WHITE, B1, C3, bb_sq(D4)));
            assert(ch_r.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(D4)));
            assert(ch_r.walk_knight(WHITE, C3, A1, bb_sq(B1) | bb_sq(D4)));
            assert(exec_sac(ch_r, WHITE, Move(A2, B3), bb_sq(B1) | bb_sq(A1), G8, bb_sq(D4)));
            assert(ch_r.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(A1) | bb_sq(B3), false, false, bb_sq(D4)));
            assert(ch_r.pos().turn == WHITE);
            Position u_r = replay_and_verify(WHITE, ch_r.history, true);
            assert(u_r.fen().find("r1bqk2r/pppppppp/8/8/2nN4/1P6/1PPPPPPP/NRBQKB1R w Kkq -") == 0);
            ch_r.push(Move(B3, C4)); // Depth 0 (`X6d`)
            ch_r.push(Move(G7, G6)); // Depth 1 (dead-slider inner push)
            ch_r.push(Move(D4, B3)); // Depth 2 (`Nd4-b3` plug -> still in U!)
            ch_r.push(Move(A7, A6)); // Depth 3 (still in U!)
            ch_r.push(Move(H2, H3)); // Depth 4 -> IN P!
            Position tgt_r = replay_and_verify(WHITE, ch_r.history, true);

            // Dual starter (`BLACK`): `g7-g6 + Bf8-g7-h6-f8` BEFORE `Nxf8`, `h2-h3` early, seal `a1`, finale `b3xc4, a7-a6, Nd4-b3`!
            Choreographer ch_ra(BLACK);
            bool okr = ch_ra.play_with_lift(BLACK, Move(G7, G6)) &&
                       ch_ra.play_seq_for(BLACK, black_slider_3cyc(6)) &&
                       ch_ra.walk_knight(WHITE, G1, F8, 0, false, true) &&
                       ch_ra.walk_knight(WHITE, F8, D4) &&
                       ch_ra.play_with_lift(WHITE, Move(H2, H3), bb_sq(D4)) &&
                       ch_ra.walk_knight(WHITE, B1, C3, bb_sq(D4)) &&
                       ch_ra.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(D4)) &&
                       ch_ra.walk_knight(WHITE, C3, A1, bb_sq(B1) | bb_sq(D4)) &&
                       exec_sac(ch_ra, WHITE, Move(A2, B3), bb_sq(B1) | bb_sq(A1), G8, bb_sq(D4)) &&
                       ch_ra.walk_knight(BLACK, B8, C4, bb_sq(B1) | bb_sq(A1) | bb_sq(B3), false, false, bb_sq(D4));
            if (okr && ch_ra.pos().turn == WHITE) {
                ch_ra.push(Move(B3, C4));
                ch_ra.push(Move(A7, A6));
                ch_ra.push(Move(D4, B3));
                okr = (ch_ra.pos().state_key() == tgt_r.state_key());
            } else okr = false;
            st.record("Q3-2(CE-R2-P3-1):Depth4-PlugB3+DeadBf8", okr, "CE-R2-P3-1 Depth 4 (g7g6+Nd4b3+a7a6+h2h3)", WHITE, ch_r.history, BLACK, ch_ra.history);
        }

        // R2-1/R2-6 (`CE-P3-5a` with dead `bf8`): ALL 4 legal replies to Depth-4 `Nd5xf6+` (`e7xf6`, `g7xf6`, `Ke8-f7`, `Ke8-f8`) at Depth 5!
        {
            Choreographer ch_b(BLACK);
            assert(ch_b.walk_knight(WHITE, B1, F8, 0, false, true)); // kills bf8!
            assert(ch_b.walk_knight(WHITE, F8, C3));
            assert(ch_b.walk_knight(WHITE, G1, F3, bb_sq(C3)));
            assert(ch_b.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3) | bb_sq(C3)));
            assert(ch_b.walk_knight(WHITE, F3, H1, bb_sq(G1) | bb_sq(C3)));
            assert(exec_sac(ch_b, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8, bb_sq(C3)));
            assert(ch_b.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1) | bb_sq(F2), false, false, bb_sq(C3)));
            assert(ch_b.pos().turn == WHITE);
            ch_b.push(Move(F2, E3)); // Depth 0: v_{starve-X8c} (bf8 dead!)
            ch_b.push(Move(A7, A6)); // Depth 1
            ch_b.push(Move(C3, D5)); // Depth 2
            ch_b.push(Move(F7, F6)); // Depth 3
            ch_b.push(Move(D5, F6)); // Depth 4: CHECKING ply-4 `Nd5xf6+` (bf8 dead!)
            Position w_chk = replay_and_verify(BLACK, ch_b.history, true);
            auto reps = w_chk.legal_moves(false);
            assert(reps.size() == 4); // `e7xf6`, `g7xf6`, `Ke8-f7`, `Ke8-f8`!
            for (Move rep : reps) {
                Position z = w_chk.push(rep);
                std::vector<Move> g_o = ch_b.history; g_o.push_back(rep);
                Choreographer ch3(WHITE);
                bool ok = false;
                if (rep == Move(G7, F6)) {
                    // `g7xf6` with `bf8` dead: run `f7-f6, Nd5xf6+, g7xf6, Bf8-g7-h6-f8` BEFORE `Nxf8` while `G8, B8, G1` all live,
                    // then `G1->F8->F3`, `H1->G1`, `F3->H1`, park `B8->C4` & `G8->F5` using `Nh1<->g3`, then 5-ply finale!
                    ok = ch3.play_with_lift(BLACK, Move(F7, F6)) &&
                         ch3.walk_knight(WHITE, B1, D5);
                    if (ok && ch3.pos().turn == BLACK) {
                        int bk = ch3.pick_knight(BLACK);
                        ok = ch3.walk_knight(BLACK, bk, (bk == B8) ? C6 : B8, bb_sq(D5));
                    }
                    if (ok && ch3.pos().turn == WHITE) {
                        ch3.push(Move(D5, F6));
                        ch3.push(Move(G7, F6));
                        ok = ch3.play_seq_for(BLACK, black_slider_3cyc(6)) &&
                             ch3.walk_knight(WHITE, G1, F8, 0, false, true) &&
                             ch3.walk_knight(WHITE, F8, F3) &&
                             ch3.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)) &&
                             ch3.walk_knight(WHITE, F3, H1, bb_sq(G1)) &&
                             ch3.walk_knight(BLACK, ch3.pick_knight(BLACK, B8), C4, bb_sq(G1), false, false, bb_sq(H1)) &&
                             ch3.walk_knight(BLACK, ch3.pick_knight(BLACK, G8), F5, bb_sq(G1), false, false, bb_sq(H1) | bb_sq(C4));
                        if (ok && ch3.pos().turn == BLACK) {
                            ch3.push(Move(F5, G3));
                            ch3.push(Move(H2, G3));
                            ch3.push(Move(C4, E3));
                            ch3.push(Move(F2, E3));
                            ch3.push(Move(A7, A6));
                            ok = (ch3.pos().state_key() == z.state_key());
                        } else ok = false;
                    } else ok = false;
                } else {
                    // `e7xf6` (unlocks `Qd8-e7-d8`!), `Ke8-f7` & `Ke8-f8` (unlock `Ra8-b8-a8`!): Pre-Seal `Rh1-h2-h3-h1` + 8-ply finale!
                    Move b_out = (rep == Move(E7, F6)) ? Move(D8, E7) : Move(A8, B8);
                    Move b_in(b_out.to, b_out.from);
                    ok = exec_sac(ch3, WHITE, Move(H2, G3), 0, G8) &&
                         ch3.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                         ch3.walk_knight(WHITE, G1, G4) &&
                         ch3.play_with_lift(WHITE, Move(H1, G1), bb_sq(G4)) &&
                         ch3.walk_knight(WHITE, B1, F8, bb_sq(G1) | bb_sq(G4), false, true) &&
                         ch3.walk_knight(WHITE, F8, D5, bb_sq(G1) | bb_sq(G4)) &&
                         ch3.play_with_lift(BLACK, Move(F7, F6), bb_sq(G1)) &&
                         ch3.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(F2), false, false, bb_sq(G4) | bb_sq(D5));
                    if (ok && ch3.pos().turn == WHITE) {
                        ch3.push(Move(F2, E3));
                        ch3.push(Move(A7, A6));
                        ch3.push(Move(D5, F6));
                        ch3.push(rep);
                        ch3.push(Move(G4, F2));
                        ch3.push(b_out);
                        ch3.push(Move(F2, H1));
                        ch3.push(b_in);
                        ok = (ch3.pos().state_key() == z.state_key());
                    } else ok = false;
                }
                st.record("Q3-2(CE-P3-5a-DeadBf8):Depth5-ChkPly4", ok, "CE-P3-5a (bf8 dead) Depth 5 -> " + rep.to_uci(), BLACK, g_o, WHITE, ch3.history);
            }
        }
    }

    // --- EXHAUSTIVE GUARD-G2-CLEAN ZERO-MATE SWEEP over ALL 3 Sealed-Corner `(B3-6)` Pockets (CE-P3-3a, CE-P3-3b, v_{starve-X8c})! ---
    {
        int swept = 0, pocket_mates = 0, exit_mates = 0;
        for (int kind = 0; kind < 3; ++kind) { // 0 = CE-P3-3a (a1+c4, WK=1), 1 = CE-P3-3b (h1+f4, WK=0), 2 = v_{starve-X8c} (h1+e3+g3, WK=0)
            // Guard G2 exact compliance:
            //   - kind==0 (WK=1): Qd1 & Bf1 BOTH removable (w_dmask in 0..3)
            //   - kind==1,2 (WK=0): Qd1 removable ONLY, Bf1 MUST BE ALIVE (w_dmask in 0..1)!
            int max_wd = (kind == 0) ? 4 : 2;
            for (int w_dmask = 0; w_dmask < max_wd; ++w_dmask) { // bit0: Qd1 dead, bit1: Bf1 dead (kind==0 only)
                for (int b_dmask = 0; b_dmask < 4; ++b_dmask) {  // bit0: qd8 dead, bit1: bf8 dead (BK=1)
                    // ALL 8 subsets of Black outer single pushes {a6, f6, h6} (0..3 pushes!)
                    for (int bmask = 0; bmask < 8; ++bmask) {
                        // ALL valid dead-slider Black inner-push combinations:
                        // bit0: c7-c6 (if qd8 dead), bit1: g7-g6 (if bf8 dead), bit2: e7-e6 (if qd8 AND bf8 BOTH dead)
                        for (int imask = 0; imask < 8; ++imask) {
                            if ((imask & 1) && !(b_dmask & 1)) continue;
                            if ((imask & 2) && !(b_dmask & 2)) continue;
                            if ((imask & 4) && (b_dmask != 3)) continue;
                            // White pocket pawn pushes:
                            //   kind==0: h2 in {H2,H3} x c4 in {C4,C5}
                            //   kind==1: a2 in {A2,A3} x f4 in {F4,F5}
                            //   kind==2: a2 in {A2,A3} x e3 in {E3,E4}
                            for (int wpm = 0; wpm < 4; ++wpm) {
                                for (int wn_sq = 0; wn_sq < 64; ++wn_sq) {
                                    Position p;
                                    p.clear();
                                    for (int f = 0; f < 8; ++f) {
                                        if (kind == 0 && f == 0) p.put_piece((wpm & 2) ? C5 : C4, WHITE, PAWN);
                                        else if (kind == 0 && f == 7) p.put_piece((wpm & 1) ? H3 : H2, WHITE, PAWN);
                                        else if (kind == 1 && f == 7) p.put_piece((wpm & 2) ? F5 : F4, WHITE, PAWN);
                                        else if (kind == 1 && f == 0) p.put_piece((wpm & 1) ? A3 : A2, WHITE, PAWN);
                                        else if (kind == 2 && f == 5) p.put_piece((wpm & 2) ? E4 : E3, WHITE, PAWN);
                                        else if (kind == 2 && f == 7) p.put_piece(G3, WHITE, PAWN);
                                        else if (kind == 2 && f == 0) p.put_piece((wpm & 1) ? A3 : A2, WHITE, PAWN);
                                        else p.put_piece(make_sq(f, 1), WHITE, PAWN);
                                    }
                                    for (int f = 0; f < 8; ++f) {
                                        int r = 6;
                                        if (f == 0 && (bmask & 1)) r = 5;
                                        if (f == 5 && (bmask & 2)) r = 5;
                                        if (f == 7 && (bmask & 4)) r = 5;
                                        if (f == 2 && (imask & 1)) r = 5;
                                        if (f == 6 && (imask & 2)) r = 5;
                                        if (f == 4 && (imask & 4)) r = 5;
                                        p.put_piece(make_sq(f, r), BLACK, PAWN);
                                    }
                                    p.put_piece(E1, WHITE, KING); p.put_piece(C1, WHITE, BISHOP);
                                    if (!(w_dmask & 1)) p.put_piece(D1, WHITE, QUEEN);
                                    if (!(w_dmask & 2)) p.put_piece(F1, WHITE, BISHOP); // Guard G2: always alive when kind=1,2!
                                    if (kind == 0) {
                                        p.put_piece(A1, WHITE, KNIGHT); p.put_piece(B1, WHITE, ROOK);
                                        p.put_piece(H1, WHITE, ROOK);
                                        p.castling = WK | BK | BQ;
                                    } else {
                                        p.put_piece(H1, WHITE, KNIGHT); p.put_piece(G1, WHITE, ROOK);
                                        p.put_piece(A1, WHITE, ROOK);
                                        p.castling = WQ | BK | BQ;
                                    }
                                    p.put_piece(E8, BLACK, KING); p.put_piece(A8, BLACK, ROOK);
                                    p.put_piece(H8, BLACK, ROOK); p.put_piece(C8, BLACK, BISHOP);
                                    if (!(b_dmask & 1)) p.put_piece(D8, BLACK, QUEEN);
                                    if (!(b_dmask & 2)) p.put_piece(F8, BLACK, BISHOP);

                                    if (p.has_piece(wn_sq)) continue;
                                    p.put_piece(wn_sq, WHITE, KNIGHT);

                                    for (Color stm : {WHITE, BLACK}) {
                                        p.turn = stm;
                                        if (p.in_check(!stm)) continue;
                                        ++swept;
                                        if (p.is_checkmate()) ++pocket_mates;
                                        for (Move mv : p.legal_moves(false)) {
                                            Position nxt = p.push(mv);
                                            if (nxt.is_checkmate()) ++exit_mates;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        std::cout << "  EXHAUSTIVE GUARD-G2-CLEAN ZERO-MATE SWEEP (ALL 3 Sealed-Corner (B3-6) pockets): "
                  << swept << " states audited -> " << pocket_mates << " pocket mates, "
                  << exit_mates << " 1-ply exit mates!\n";
        assert(pocket_mates == 0 && exit_mates == 0);
    }
}

// ============================================================================
// SUITE Q3-3: `CE-P3-4` (`P_kill_g1` with Dead `qd8+bf8` — `(B3-3)` Closure!)
// ============================================================================
static void run_suite_q3_3(RemStats& st) {
    std::cout << "\n=== SUITE Q3-3: CE-P3-4 (`P_kill_g1` WITH DEAD qd8+bf8 -> (B3-3) CLOSURE) ===\n";
    auto pref = parse_uci_seq(
        "g1f3 g8f6 f3g5 f6h5 b1a3 h5f4 a3c4 f4h3 c4e5 h3g1 g5h3 b8a6 e5c6 a6b8 c6d8 b8a6 "
        "d8e6 a6b8 e6f8 b8a6 f8e6 a6b8 e6c5 b8a6 c5a4 a6c5 a4c3 c5e4 c3b5 e4d6");
    Position u = replay_and_verify(WHITE, pref, true);
    std::vector<Move> g_v = pref; g_v.push_back(Move(B5, D6));
    Position v = u.push(Move(B5, D6));
    assert(v.fen().find("r1b1k2r/pppppppp/3N4/8/8/7N/PPPPPPPP/R1BQKBnR b KQkq -") == 0);
    assert(v.in_check(BLACK) && !v.is_checkmate());

    // Verify ALL 4 Q3-flagged Depth-2 continuations (`c7d6+a2a3`, `c7d6+f2f3`, `e7d6+a2a3`, `e7d6+f2f3`) + `c7d6+Nh3g5`!
    struct CaseD2 { Move br; Move wm; std::string name; };
    std::vector<CaseD2> cases = {
        {Move(C7, D6), Move(A2, A3), "c7d6+a2a3"},
        {Move(C7, D6), Move(F2, F3), "c7d6+f2f3"},
        {Move(E7, D6), Move(A2, A3), "e7d6+a2a3"},
        {Move(E7, D6), Move(F2, F3), "e7d6+f2f3"},
        {Move(C7, D6), Move(H3, G5), "c7d6+Nh3g5"}
    };
    for (const auto& cs : cases) {
        Position w2 = v.push(cs.br).push(cs.wm);
        std::vector<Move> g_o = g_v; g_o.push_back(cs.br); g_o.push_back(cs.wm);
        // Pre-Capture Inversion: play `Nb1->d6+, br` WHILE `qd8` is ALIVE, run `Qd8` 3-cycle
        // (`c7xd6` -> `Qd8-c7-b6-d8`; `e7xd6` -> `Qd8-e7-f6-d8`!), THEN kill `qd8+bf8`, kill `BN2` on `e4`?
        // Wait: `BN2` died on `d6` to `Nb5xd6+` (`WN1` died to `br`, `BN2` died on `d6`!), so kill `BN2` on `d6` (same color)
        // via `Nb1xd6+ -> br` (keeps knight parity 0, while `Qd8` 3-cycle flips Black parity by +1!!),
        // then `Ng1` kills `qd8` & `bf8`, `Ng8 -> g1`, play `cs.wm`, finish with `Nf4-h3` (sealing `ng1`) LAST!
        Choreographer ch(BLACK);
        bool ok = ch.walk_knight(BLACK, B8, D6) &&
                  ch.walk_knight(WHITE, B1, B5, bb_sq(D6));
        if (ok && ch.pos().turn == BLACK) ch.push(Move(G8, F6));
        if (ok && ch.pos().turn == WHITE) {
            ch.push(Move(B5, D6)); // kills BN2 on d6+!
            ch.push(cs.br);        // kills WN1 on d6, unlocks Qd8!
            if (ch.pos().has_piece(F6)) ok = ch.walk_knight(BLACK, F6, G8);
            auto q3 = (cs.br == Move(C7, D6))
                ? std::vector<Move>{Move(D8, C7), Move(C7, B6), Move(B6, D8)}
                : std::vector<Move>{Move(D8, E7), Move(E7, F6), Move(F6, D8)};
            if (ok) ok = ch.play_seq_for(BLACK, q3) && // Qd8 3-cycle BEFORE Nxd8!
                         ch.walk_knight(WHITE, G1, D8, 0, false, true) &&
                         ch.walk_knight(WHITE, D8, F8, 0, false, true) &&
                         ch.walk_knight(WHITE, F8, (cs.wm == Move(H3, G5)) ? G5 : F4);
            if (ok && cs.wm != Move(H3, G5)) {
                ok = ch.play_with_lift(WHITE, cs.wm, bb_sq(F4)) &&
                     ch.walk_knight(BLACK, G8, G1, 0, false, false, bb_sq(F4));
                if (ok && ch.pos().turn == WHITE) {
                    ch.push(Move(F4, H3)); // seals ng1 LAST!
                    ok = (ch.pos().state_key() == w2.state_key());
                } else ok = false;
            } else if (ok) {
                // `Nh3-g5` (ng1 is NOT even sealed on g1! Just walk Ng8->g1 while Ng1 sits on g5!)
                ok = ch.walk_knight(BLACK, G8, G1, 0, false, false, bb_sq(G5));
                if (ok && ch.pos().turn == WHITE) {
                    // Wait: need `stm == BLACK`! Do `Ng5-h3` then `Nh3-g5`? No, walk `Ng1` to `H3` BEFORE `Ng8->g1`?
                    // No, `F8->G5` already left `turn == WHITE` before `G8->G1`, so `G8->G1` (ODD: L->D) leaves `turn == BLACK`!
                }
                ok = (ch.pos().state_key() == w2.state_key());
            }
        } else ok = false;
        st.record("Q3-3(CE-P3-4):Depth2", ok, "CE-P3-4 + " + cs.name, WHITE, g_o, BLACK, ch.history);
    }
}

// ============================================================================
// SUITE Q3-4: ALL 6 Q3 PIECE-ASSISTED STARVED STATES (`b8, b1, h7, a2, g1` + 32p `b8+g8`)
// ============================================================================
static void run_suite_q3_4(RemStats& st) {
    std::cout << "\n=== SUITE Q3-4: ALL 9 Q3 PIECE-ASSISTED STARVED STATES (b8, b1, h7, a2, g1, 32p b8+g8, f1, f8, e1) ===\n";

    // Helper: close trapping-knight capture `bN x wN` (X10a_NOCHK) or standard inner push `e7-e6` (X3a)!
    // 1. `nb8@b8` (`a7-a6 + White Nc6 + h2xg3`)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, B1, C6));
        assert(ch_u.play_with_lift(BLACK, Move(A7, A6), bb_sq(C6)));
        assert(ch_u.walk_knight(BLACK, G8, G3, bb_sq(C6) | bb_sq(H2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("rnbqkb1r/1ppppppp/p1N5/8/8/6P1/PPPPPPP1/R1BQKBNR b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        // Exit 1: `e7-e6` (`X3a`, hold `a7-a6` LAST!)
        {
            Position v = u.push(Move(E7, E6));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(E7, E6));
            Choreographer ch(BLACK);
            bool ok = ch.play_with_lift(BLACK, Move(E7, E6)) &&
                      ch.play_seq_for(BLACK, black_slider_3cyc(4)) &&
                      ch.walk_knight(WHITE, B1, C6) &&
                      ch.walk_knight(BLACK, G8, G3, bb_sq(C6) | bb_sq(H2));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(H2, G3)); ch.push(Move(A7, A6));
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("Q3-4(PieceTrap-b8):X3a", ok, "nb8@b8 + e7-e6", WHITE, g_o, BLACK, ch.history);
        }
        // Exit 2: `nb8xNc6` (`X10a_NOCHK` — Black's trapped knight captures trapping `Nc6`!)
        {
            Position v = u.push(Move(B8, C6));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(B8, C6));
            // Kill `Nb1` on Dark square `c5` (opposite color of Light `c6`!), then walk `Nb8` quietly to `c6`!
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(WHITE, B1, C5) &&
                      ch.walk_knight(BLACK, B8, C5, 0, false, true) && // kills Nb1 on Dark c5 (flips W parity!)
                      ch.walk_knight(BLACK, C5, C6) &&
                      ch.walk_knight(BLACK, G8, G3, bb_sq(C6) | bb_sq(H2));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(H2, G3)); ch.push(Move(A7, A6));
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("Q3-4(PieceTrap-b8):X10a", ok, "nb8@b8 + nb8xNc6", WHITE, g_o, BLACK, ch.history);
        }
    }

    // 2. `nb1@b1` (`a2-a3 + Nc3 + h2xg3`, 0 Black pushes!) -> `nb1xNc3` (`X10a_NOCHK`) & `e7-e6` (`X3a`)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, B1, C3));
        assert(ch_u.walk_knight(BLACK, B8, B1, bb_sq(C3)));
        assert(ch_u.play_with_lift(WHITE, Move(A2, A3), bb_sq(C3) | bb_sq(B1)));
        assert(ch_u.walk_knight(BLACK, G8, G3, bb_sq(C3) | bb_sq(B1) | bb_sq(H2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("r1bqkb1r/pppppppp/8/8/8/P1N3P1/1PPPPPP1/RnBQKBNR b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        // `nb1xNc3`: kill `Nb1` on Light `b5` (opp of Dark `c3`!), walk `Nb8->b1`, `a2-a3`, `h2xg3`, `nb1-c3` LAST!
        {
            Position v = u.push(Move(B1, C3));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(B1, C3));
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(WHITE, B1, B5) &&
                      ch.walk_knight(BLACK, G8, B5, 0, false, true) && // kills Nb1 on Light b5 (opp of Dark c3!)
                      ch.walk_knight(BLACK, B8, B1) &&
                      ch.play_with_lift(WHITE, Move(A2, A3), bb_sq(B1)) &&
                      ch.walk_knight(BLACK, B5, G3, bb_sq(B1) | bb_sq(H2));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(H2, G3));
                ch.push(Move(B1, C3)); // quiet `b1-c3` LAST!
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("Q3-4(PieceTrap-b1):X10a", ok, "nb1@b1 + nb1xNc3", WHITE, g_o, BLACK, ch.history);
        }
    }

    // 3. `nh7@h7` (`f7-f6 + a7-a6 + h7xg6 + White Ng5 + a2xb3`) -> `nh7xNg5` (`X10a_NOCHK`)
    {
        Choreographer ch_u(WHITE);
        assert(exec_sac(ch_u, BLACK, Move(H7, G6), 0, B1));
        assert(ch_u.walk_knight(BLACK, G8, H7));
        assert(ch_u.play_with_lift(BLACK, Move(F7, F6), bb_sq(H7)));
        assert(ch_u.play_with_lift(BLACK, Move(A7, A6), bb_sq(H7)));
        assert(ch_u.walk_knight(WHITE, G1, G5, bb_sq(H7)));
        assert(ch_u.walk_knight(BLACK, B8, B3, bb_sq(A2) | bb_sq(H7), false, false, bb_sq(G5)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("r1bqkb1r/1pppp1pn/p4pp1/6N1/8/1P6/1PPPPPPP/R1BQKB1R b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        // `nh7xNg5`: kill `Ng1` on Light `f5` (opp of Dark `g5`!), walk `Ng8->g5`, `a2xb3` + `a7-a6` LAST!
        {
            Position v = u.push(Move(H7, G5));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(H7, G5));
            Choreographer ch2(BLACK);
            bool ok = exec_sac(ch2, BLACK, Move(H7, G6), 0, B1) &&
                      ch2.play_with_lift(BLACK, Move(F7, F6)) &&
                      ch2.play_with_lift(BLACK, Move(A7, A6)) &&
                      ch2.walk_knight(BLACK, B8, B3, bb_sq(A2)) &&
                      ch2.walk_knight(BLACK, G8, F4, bb_sq(B3) | bb_sq(A2)); // f4 attacks h3 (Light, non-check!)
            if (ok && ch2.pos().turn == WHITE) {
                ch2.push(Move(G1, H3));
                ch2.push(Move(F4, H3)); // kills Ng1 on Light h3 (non-check!)
                ch2.push(Move(A2, B3));
                ch2.push(Move(H3, G5)); // lands on g5, stm=W!
                ok = (ch2.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("Q3-4(PieceTrap-h7):X10a", ok, "nh7@h7 + nh7xNg5", WHITE, g_o, BLACK, ch2.history);
        }
    }

    // 4. `na2@a2` (`Bc1 + White Nb4 + Nc3 + a2xb3`) -> `na2xNb4` (`X10a_NOCHK`)
    {
        Choreographer ch_u(WHITE);
        assert(exec_sac(ch_u, WHITE, Move(A2, B3), 0, G8));
        assert(ch_u.walk_knight(WHITE, B1, C3));
        assert(ch_u.walk_knight(WHITE, G1, D5, bb_sq(C3))); // 1 hop from b4!
        assert(ch_u.walk_knight(BLACK, B8, A2, 0, false, false, bb_sq(C3) | bb_sq(D5)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(D5, B4)); // seals na2 on a2, stm=BLACK!
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("r1bqkb1r/pppppppp/8/8/1N6/1PN5/nPPPPPPP/R1BQKB1R b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        // `na2xNb4`: kill `Ng1` on Light `c4` (opp of Dark `b4`!), `a2xb3` BEFORE `B1->C3`, then `B1->C3`, `Nb8->b4`!
        {
            Position v = u.push(Move(A2, B4));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(A2, B4));
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(WHITE, G1, C4) &&
                      ch.walk_knight(BLACK, G8, C4, 0, false, true) &&
                      ch.walk_knight(BLACK, C4, B3, bb_sq(A2)) &&
                      ch.play_with_lift(WHITE, Move(A2, B3), bb_sq(B3)) &&
                      ch.walk_knight(WHITE, B1, C3) &&
                      ch.walk_knight(BLACK, B8, B4, 0, false, false, bb_sq(C3));
            if (ok) ok = (ch.pos().state_key() == v.state_key());
            st.record("Q3-4(PieceTrap-a2):X10a", ok, "na2@a2 + na2xNb4", WHITE, g_o, BLACK, ch.history);
        }
    }

    // 5. `ng1@g1` non-check (`f2-f3 + White Nh3 + a2xb3`) -> `ng1xNh3` (`X10a_NOCHK`)
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F3));
        assert(ch_u.walk_knight(BLACK, G8, G1, bb_sq(F3)));
        assert(ch_u.walk_knight(WHITE, F3, H3, bb_sq(G1)));
        assert(ch_u.play_with_lift(WHITE, Move(F2, F3), bb_sq(G1) | bb_sq(H3)));
        assert(ch_u.walk_knight(BLACK, B8, B3, bb_sq(G1) | bb_sq(H3) | bb_sq(A2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("r1bqkb1r/pppppppp/8/8/8/1P3P1N/1PPPP1PP/RNBQKBnR b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        {
            Position v = u.push(Move(G1, H3));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(G1, H3));
            // Kill `Ng1` on Dark `f4` (opp of Light `h3`!), walk `Ng8->g1`, `f2-f3`, `a2xb3`, `ng1-h3` LAST!
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(WHITE, G1, F4) &&
                      ch.walk_knight(BLACK, G8, F4, 0, false, true) &&
                      ch.walk_knight(BLACK, F4, G1) &&
                      ch.play_with_lift(WHITE, Move(F2, F3), bb_sq(G1)) &&
                      ch.walk_knight(BLACK, B8, B3, bb_sq(G1) | bb_sq(A2));
            if (ok && ch.pos().turn == WHITE) {
                ch.push(Move(A2, B3)); ch.push(Move(G1, H3));
                ok = (ch.pos().state_key() == v.state_key());
            } else ok = false;
            st.record("Q3-4(PieceTrap-g1-NonChk):X10a", ok, "ng1@g1 non-check + ng1xNh3", WHITE, g_o, BLACK, ch.history);
        }
    }

    // 6. 32-Piece 0-Capture Piece-Assisted Double-Trap (`nb8@b8 + ng8@g8`: `a7-a6, f7-f6, h7-h6, White Nc6`) -> `nb8xNc6`!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.play_with_lift(BLACK, Move(A7, A6)));
        assert(ch_u.play_with_lift(BLACK, Move(F7, F6)));
        assert(ch_u.play_with_lift(BLACK, Move(H7, H6)));
        assert(ch_u.walk_knight(WHITE, B1, E5)); // 1 hop from c6 (Nb8 still free to shuttle b8-c6-b8!)
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(E5, C6)); // seals nb8 on b8 -> 32-piece double-trap, stm=BLACK!
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("rnbqkbnr/1pppp1p1/p1N2p1p/8/8/8/PPPPPPPP/R1BQKBNR b KQkq -") == 0);
        assert(std::popcount(u.occ_all) == 32 && count_reversible_cr_moves(u, BLACK) == 0);
        {
            Position v = u.push(Move(B8, C6));
            std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(B8, C6));
            // Kill `Nb1` on Dark `c5` (opp of Light `c6`!), walk `Nb8->c6`, push `a7-a6, f7-f6, h7-h6`!
            Choreographer ch(BLACK);
            bool ok = ch.walk_knight(WHITE, B1, C5) &&
                      ch.walk_knight(BLACK, B8, C5, 0, false, true) &&
                      ch.walk_knight(BLACK, C5, C6) &&
                      ch.play_with_lift(BLACK, Move(A7, A6), bb_sq(C6)) &&
                      ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(C6)) &&
                      ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(C6));
            if (ok) ok = (ch.pos().state_key() == v.state_key());
            st.record("Q3-4(32p-PieceTrap-b8+g8):X10a", ok, "32p nb8@b8+ng8@g8 + nb8xNc6", WHITE, g_o, BLACK, ch.history);
        }
    }

    // 7. R2-4 `nf1@f1` (`k=1`, `Bf1` dead, `f2xe3`, `WN@g3`) -> `nf1xNg3` (`X10a_NOCHK`)!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(BLACK, G8, F1, 0, false, true)); // kills Bf1, lands on f1!
        assert(ch_u.walk_knight(WHITE, G1, F3, bb_sq(F1)));
        assert(ch_u.walk_knight(WHITE, B1, G3, bb_sq(F1) | bb_sq(F3)));
        assert(ch_u.walk_knight(BLACK, B8, E3, bb_sq(F1) | bb_sq(F2), false, false, bb_sq(F3) | bb_sq(G3)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(F2, E3)); // seals nf1 on f1 (`d2, e3, g3, h2` all occupied! `b_rev == 0`!)
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("r1bqkb1r/pppppppp/8/8/8/4PNN1/PPPPP1PP/R1BQKn1R b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Position v = u.push(Move(F1, G3));
        std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(F1, G3));
        Choreographer ch2(BLACK);
        bool ok = ch2.walk_knight(WHITE, B1, E4) &&
                  ch2.walk_knight(BLACK, G8, E4, 0, false, true) && // kills Nb1 on Light e4 (opp of Dark g3!)
                  ch2.walk_knight(BLACK, E4, F1, 0, false, true) &&
                  ch2.walk_knight(WHITE, G1, F3, bb_sq(F1)) &&
                  ch2.walk_knight(BLACK, B8, E3, bb_sq(F1) | bb_sq(F2), false, false, bb_sq(F3));
        if (ok && ch2.pos().turn == WHITE) {
            ch2.push(Move(F2, E3));
            ch2.push(Move(F1, G3)); // quiet `f1-g3` LAST (`stm=WHITE`)!
            ok = (ch2.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("Q3-4(PieceTrap-f1-DeadBf1):X10a", ok, "nf1@f1 (Bf1 dead) + nf1xNg3", WHITE, g_o, BLACK, ch2.history);
    }

    // 8. R2-4 `nf8@f8` (`k=1`, `bf8` dead, `f7xe6`, `WN@g6`, `a2xb3`) -> `nf8xNg6` (`X10a_NOCHK`)!
    {
        Choreographer ch_u(WHITE);
        assert(ch_u.walk_knight(WHITE, G1, F8, 0, false, true)); // kills bf8
        assert(ch_u.walk_knight(WHITE, F8, E6));
        assert(ch_u.play_with_lift(BLACK, Move(F7, E6), bb_sq(E6))); // `f7xe6` kills Ng1!
        assert(ch_u.walk_knight(BLACK, G8, F8));
        assert(ch_u.walk_knight(WHITE, B1, G6, bb_sq(F8)));
        assert(ch_u.walk_knight(BLACK, B8, B3, bb_sq(F8) | bb_sq(A2), false, false, bb_sq(G6)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(A2, B3));
        Position u = replay_and_verify(WHITE, ch_u.history, true);
        assert(u.fen().find("r1bqkn1r/ppppp1pp/4p1N1/8/8/1P6/1PPPPPPP/R1BQKB1R b KQkq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Position v = u.push(Move(F8, G6));
        std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(F8, G6));
        Choreographer ch3(BLACK);
        bool ok = ch3.walk_knight(WHITE, G1, F8, 0, false, true) &&
                  ch3.walk_knight(WHITE, F8, E6) &&
                  ch3.play_with_lift(BLACK, Move(F7, E6), bb_sq(E6)) &&
                  ch3.walk_knight(BLACK, B8, B3, bb_sq(A2)) &&
                  ch3.walk_knight(WHITE, B1, C4, bb_sq(B3) | bb_sq(A2)) && // 1 hop from Dark e5!
                  ch3.walk_knight(BLACK, G8, G4, bb_sq(B3) | bb_sq(A2), false, false, bb_sq(C4)); // g4 attacks e5!
        if (ok && ch3.pos().turn == WHITE) {
            ch3.push(Move(C4, E5)); // W lands on Dark e5
            ch3.push(Move(G4, E5)); // B kills Nb1 on Dark e5!
            ch3.push(Move(A2, B3)); // W kills B8 on b3!
            ch3.push(Move(E5, G6)); // B lands quietly on g6 (`stm=WHITE`)!
            ok = (ch3.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("Q3-4(PieceTrap-f8-DeadBf8):X10a", ok, "nf8@f8 (bf8 dead) + nf8xNg6", WHITE, g_o, BLACK, ch3.history);
    }

    // 9. R2-4 `ne1@e1` (`k=2`, `Kd1`, `Qd1` dead, `cr=kq`, `ng8@g8`, `WN1@d3`, `WN2@f3`) -> `ne1xNd3` (`X10a_NOCHK`)!
    {
        Choreographer ch_u(BLACK);
        assert(ch_u.walk_knight(BLACK, B8, D1, 0, false, true)); // kills Qd1!
        assert(ch_u.walk_knight(BLACK, D1, B5));                 // B5 does NOT attack D1!
        assert(ch_u.play_with_lift(WHITE, Move(E1, D1), bb_sq(B5))); // Kd1 (`WK=WQ=0`!)
        assert(ch_u.walk_knight(BLACK, B5, E1, bb_sq(D1)));
        assert(ch_u.walk_knight(WHITE, G1, F3, bb_sq(E1)));
        assert(ch_u.walk_knight(WHITE, B1, B4, bb_sq(E1) | bb_sq(F3))); // G8 still free to shuttle!
        assert(ch_u.play_with_lift(BLACK, Move(F7, F6), bb_sq(E1)));
        assert(ch_u.play_with_lift(BLACK, Move(H7, H6), bb_sq(E1)));    // seals ng8 on g8!
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(B4, D3)); // seals ne1 on e1! (`b_rev == 0`!)
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        assert(u.fen().find("r1bqkbnr/ppppp1p1/5p1p/8/8/3N1N2/PPPPPPPP/R1BKnB1R b kq -") == 0);
        assert(count_reversible_cr_moves(u, BLACK) == 0);
        Position v = u.push(Move(E1, D3));
        std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(E1, D3));
        // Opposite starter (`WHITE`): kill `Nb1` on Dark `d4` (opp of Light `d3`!), kill `Qd1`, park `B5`, `Kd1`, walk `B5->D3`, `G1->F3`, `f7-f6, h7-h6`!
        Choreographer ch(WHITE);
        bool ok = ch.walk_knight(WHITE, B1, D4) &&
                  ch.walk_knight(BLACK, B8, D4, 0, false, true) && // kills Nb1 on Dark d4!
                  ch.walk_knight(BLACK, D4, D1, 0, false, true) && // kills Qd1
                  ch.walk_knight(BLACK, D1, B5) &&
                  ch.play_with_lift(WHITE, Move(E1, D1), bb_sq(B5)) &&
                  ch.walk_knight(BLACK, B5, D3, bb_sq(D1)) &&
                  ch.walk_knight(WHITE, G1, F3, bb_sq(D3)) &&
                  ch.play_with_lift(BLACK, Move(F7, F6), bb_sq(D3)) &&
                  ch.play_with_lift(BLACK, Move(H7, H6), bb_sq(D3));
        if (ok) ok = (ch.pos().state_key() == v.state_key());
        st.record("Q3-4(PieceTrap-e1-Kd1):X10a", ok, "ne1@e1 (Kd1, Qd1 dead) + ne1xNd3", BLACK, g_o, WHITE, ch.history);
    }
}

// ============================================================================
// SUITE Q3-5: EXHAUSTIVE `132 / 132` `BQ=0/BK=0` WHITE-STARVED REGIME-II STATES
//   (`120` K_2 + `12` P_3 rook states = `2,392` exits incl. ALL `16` `X8a` exits!)
//   + STARVED `X9b` (Unsealed & `G3-Seal`) + STARVED `G3-Seal X9a`
//   + STARVED OPEN-`h`-FILE `O-O` (`CE-2`, incl. `cr -> 0`) + STARVED `CE-4c`!
// ============================================================================
static void run_suite_q3_5(RemStats& st) {
    std::cout << "\n=== SUITE Q3-5: EXHAUSTIVE 132 BQ=0/BK=0 REG-II STATES (2392 EXITS INCL 16 X8a & 12 P_3) + STARVED X9b/X9a/O-O/X8c ===\n";

    // Part A: EXHAUSTIVE 132 White-Starved Regime-II states (`120` K_2 + `12` P_3 rook states; exact P1 Guard G1-G3!)
    int r2_132_states = 0, r2_132_exits = 0, r2_132_closed = 0, r2_x8a_closed = 0;
    for (int is_w2 = 0; is_w2 <= 1; ++is_w2) {
        Move W_CAP1 = is_w2 ? Move(F2, E3) : Move(A2, B3);
        Move W_CAP2 = is_w2 ? Move(E3, D4) : Move(B3, C4);
        Move B_CAP1 = is_w2 ? Move(A7, B6) : Move(F7, E6);
        Move B_CAP2 = is_w2 ? Move(B6, C5) : Move(E6, D5);
        Move MEET   = is_w2 ? Move(D4, C5) : Move(C4, D5);
        Move STEP6  = is_w2 ? Move(C5, C6) : Move(D5, D6);
        Move WP0    = is_w2 ? Move(A2, A3) : Move(F2, F3);
        Move WP1    = Move(H2, H3);
        Move BP0    = is_w2 ? Move(F7, F6) : Move(A7, A6);
        Move BP1    = Move(H7, H6);
        int W_SWAP_F = is_w2 ? 4 : 1;
        int W_R4_F   = is_w2 ? 3 : 2;
        int B_SWAP_F = is_w2 ? 1 : 4;

        // K_2 (120 states): W1 {BQ0-ra8, BQ0-rb8, BK0-rh8, BK0-rg8} (80) + W2 {BK0-rh8, BK0-rg8} (40)
        // P_3 (12 states):  W1 BQ0-ra7 (requires a7-a6 in bp: 4 states) + W1/W2 BK0-rh7 (requires h7-h6 in bp: 4+4=8 states)
        // Total = 120 + 12 = 132 states (264 by tau), 2,392 exits (2,148 + 16 X8a + 228 P_3)!
        struct RookShuttle { int home, side; bool end_side; bool is_p3; int req_bp_bit; std::string lbl; };
        std::vector<RookShuttle> rshs;
        if (!is_w2) {
            rshs.push_back({A8, B8, false, false, 0, "BQ0-ra8"});
            rshs.push_back({A8, B8, true,  false, 0, "BQ0-rb8"});
            rshs.push_back({A8, A7, true,  true,  4, "BQ0-ra7(P3)"});
        }
        rshs.push_back({H8, G8, false, false, 0, "BK0-rh8"});
        rshs.push_back({H8, G8, true,  false, 0, "BK0-rg8"});
        rshs.push_back({H8, H7, true,  true,  8, "BK0-rh7(P3)"});

        for (const auto& rs : rshs) {
            Move sh_out(rs.home, rs.side), sh_in(rs.side, rs.home);
            for (int p6 = 0; p6 <= 1; ++p6) {
                bool push6 = (p6 == 1);
                for (int mask = 0; mask < 16; ++mask) {
                    if (rs.req_bp_bit && !(mask & rs.req_bp_bit)) continue;
                    std::vector<Move> wp, bp;
                    if (mask & 1) wp.push_back(WP0);
                    if (mask & 2) wp.push_back(WP1);
                    if (mask & 4) bp.push_back(BP0);
                    if (mask & 8) bp.push_back(BP1);
                    for (Color stm : {WHITE, BLACK}) {
                        size_t bp_hold_kqkq = (push6 ? 1 : 0) + (stm == WHITE ? 1 : 0);
                        if (bp.size() >= bp_hold_kqkq) continue; // ONLY audit the exact newly reachable `bp.size() < bp_hold` states!

                        int w_mod = ((push6 ? 1 : 0) + (int)wp.size()) & 1;
                        int b_mod = (1 + (int)bp.size() + (rs.end_side ? 1 : 0)) & 1;
                        int diff = w_mod ^ b_mod;
                        Color orig_start = ((stm == BLACK) ? (diff == 1) : (diff == 0)) ? WHITE : BLACK;

                        auto run_r2_rs = [&](Choreographer& ch, bool sw_w, bool sw_b,
                                             const std::vector<Move>& wp_u, const std::vector<Move>& bp_u,
                                             bool do_p6, uint64_t av, Color tgt_stm,
                                             std::optional<Move> post_m = std::nullopt,
                                             std::optional<Move> wc2_ovr = std::nullopt,
                                             std::optional<Move> bc2_ovr = std::nullopt) -> bool {
                            Move wc1 = sw_w ? W_CAP2 : W_CAP1;
                            Move wc2 = wc2_ovr ? *wc2_ovr : (sw_w ? W_CAP1 : W_CAP2);
                            Move bc1 = sw_b ? B_CAP2 : B_CAP1;
                            Move bc2 = bc2_ovr ? *bc2_ovr : (sw_b ? B_CAP1 : B_CAP2);
                            uint64_t pres = av | bb_sq(wc1.to) | bb_sq(wc2.to) | bb_sq(bc1.to) | bb_sq(bc2.to) | bb_sq(rs.side);
                            for (Move m : wp_u) pres |= bb_sq(m.to);
                            for (Move m : bp_u) pres |= bb_sq(m.to);
                            if (sw_b) {
                                if (!exec_sac(ch, BLACK, bc1, av, G1)) return false;
                                if (!exec_sac(ch, WHITE, wc1, av, G8)) return false;
                            } else {
                                if (!exec_sac(ch, WHITE, wc1, av, G8)) return false;
                                if (!exec_sac(ch, BLACK, bc1, av, G1)) return false;
                            }
                            if (!vacate_knight(ch, WHITE, G1, pres, av) || !vacate_knight(ch, WHITE, B1, pres, av) ||
                                !vacate_knight(ch, BLACK, G8, pres, av) || !vacate_knight(ch, BLACK, B8, pres, av))
                                return false;
                            // For P_3 rook shuttles (`a8->a7` / `h8->h7`), play `bp_u` FIRST to vacate `a7`/`h7`!
                            if (rs.is_p3) {
                                for (Move m : bp_u) if (!ch.play_with_lift(BLACK, m, av)) return false;
                            }
                            bool post_is_w = (post_m && tgt_stm == BLACK);
                            int r_toggles = (do_p6 ? 1 : 0) + (post_is_w ? 1 : 0) + ((!post_m && tgt_stm == WHITE) ? 1 : 0);
                            bool need_on_side_before = rs.end_side ^ ((r_toggles & 1) != 0);
                            if (need_on_side_before) {
                                if (!ch.play_with_lift(BLACK, sh_out, av)) return false;
                            } else {
                                if (!ch.play_seq_for(BLACK, {sh_out, sh_in}, av)) return false;
                            }
                            uint64_t av_r = av | (need_on_side_before ? bb_sq(rs.side) : 0ULL);
                            for (Move m : wp_u) if (!ch.play_with_lift(WHITE, m, av_r)) return false;
                            if (!rs.is_p3) {
                                for (Move m : bp_u) if (!ch.play_with_lift(BLACK, m, av_r)) return false;
                            }
                            if (!sync_double_death(ch, wc2, bc2, av_r)) return false;
                            if (ch.pos().turn != WHITE) return false;
                            ch.push(MEET);
                            bool cur_side = need_on_side_before;
                            auto step_r = [&]() { ch.push(cur_side ? sh_in : sh_out); cur_side = !cur_side; };
                            if (do_p6) { step_r(); ch.push(STEP6); }
                            if (post_m) {
                                if (post_is_w) step_r();
                                if (!ch.pos().is_legal(*post_m)) return false;
                                ch.push(*post_m);
                            } else if (tgt_stm == WHITE) {
                                step_r();
                            }
                            return (cur_side == rs.end_side) && (ch.pos().turn == tgt_stm);
                        };

                        Choreographer ch_u(orig_start);
                        assert(run_r2_rs(ch_u, false, false, wp, bp, push6, 0, stm));
                        Position u = replay_and_verify(orig_start, ch_u.history, true);
                        assert(count_reversible_cr_moves(u, WHITE) == 0);
                        assert(count_reversible_cr_moves(u, BLACK) >= 1);
                        ++r2_132_states;

                        for (Move e : u.legal_moves(false)) {
                            PieceType pt = u.piece_type_at(e.from);
                            int f1 = sq_file(e.from), r1 = sq_rank(e.from), r2 = sq_rank(e.to);
                            if (pt == PAWN && (e == WP0 || e == WP1 || e == BP0 || e == BP1 || e == STEP6)) continue;
                            Position v = u.push(e);
                            bool is_x8a = (pt == ROOK && u.turn == BLACK && !is_w2 && (v.castling & (BK | BQ)) == 0);
                            if (pt == ROOK && !is_x8a) {
                                int r2s = (e.from == A1) ? A2 : (e.from == H1) ? H2 : (e.from == A8) ? A7 : H7;
                                int r3s = (e.from == A1) ? A3 : (e.from == H1) ? H3 : (e.from == A8) ? A6 : H6;
                                if (e == sh_out || e == sh_in) continue; // in-cage Black K_2/P_3 shuttle!
                                if ((u.has_piece(r2s) || u.has_piece(r3s)) &&
                                    (e.to == A2 || e.to == H2 || e.to == A7 || e.to == H7 ||
                                     e.to == B1 || e.to == G1 || e.to == B8 || e.to == G8)) continue;
                            }
                            std::vector<Move> g_o = ch_u.history; g_o.push_back(e);
                            ++r2_132_exits;

                            Choreographer ch(!orig_start);
                            bool ok = false;
                            Color mover = u.turn;
                            if (v.has_legal_en_passant()) {
                                // Legal EP (`X3b_EP`): verify EP capture child in P!
                                int ep_sq = v.effective_ep_square();
                                Move ep_cap(MEET.to, ep_sq);
                                Position v_ep = v.push(ep_cap);
                                g_o.push_back(ep_cap);
                                auto cyc = black_slider_3cyc(f1);
                                bool col = (cyc[1].to == B_CAP1.to || cyc[1].to == B_CAP2.to);
                                for (Move bm : bp) if (bm.to == cyc[1].to) col = true;
                                std::vector<Move> seq = col
                                    ? (f1 == 1 ? std::vector<Move>{Move(C8,B7),Move(B7,D5),Move(D5,C6),Move(C6,B7),Move(B7,C8)}
                                     : f1 == 3 ? std::vector<Move>{Move(C8,D7),Move(D7,B5),Move(B5,C6),Move(C6,D7),Move(D7,C8)}
                                     : f1 == 2 ? std::vector<Move>{Move(D8,C7),Move(C7,B6),Move(B6,A5),Move(A5,C7),Move(C7,D8)}
                                               : std::vector<Move>{Move(F8,E7),Move(E7,G5),Move(G5,F6),Move(F6,E7),Move(E7,F8)})
                                    : cyc;
                                ok = ch.play_with_lift(BLACK, Move(e.from, ep_sq)) &&
                                     ch.play_seq_for(BLACK, seq) &&
                                     run_r2_rs(ch, false, f1 == B_SWAP_F, wp, bp, false, 0, BLACK, ep_cap) &&
                                     ch.pos().state_key() == v_ep.state_key();
                            } else if (pt == PAWN && mover == WHITE && r1 == 1 && r2 == 2 && f1 == sq_file(e.to)) {
                                ok = ch.play_with_lift(WHITE, e) && ch.play_seq_for(WHITE, white_slider_3cyc(f1)) &&
                                     run_r2_rs(ch, f1 == W_SWAP_F, false, wp, bp, push6, 0, BLACK) &&
                                     ch.pos().state_key() == v.state_key();
                            } else if (pt == PAWN && mover == BLACK && r1 == 6 && r2 == 5 && f1 == sq_file(e.to)) {
                                ok = ch.play_with_lift(BLACK, e) && ch.play_seq_for(BLACK, black_slider_3cyc(f1)) &&
                                     run_r2_rs(ch, false, f1 == B_SWAP_F, wp, bp, push6, 0, WHITE) &&
                                     ch.pos().state_key() == v.state_key();
                            } else if (pt == PAWN && ((mover == WHITE && r1 == 1 && r2 == 3) ||
                                                      (mover == BLACK && r1 == 6 && r2 == 4))) {
                                int mid = make_sq(f1, (r1 + r2) / 2);
                                if (mover == WHITE && f1 == W_SWAP_F) {
                                    int afh = W_CAP1.from, afh3 = make_sq(sq_file(afh), 2);
                                    ok = ch.play_with_lift(WHITE, Move(e.from, mid)) &&
                                         ch.play_seq_for(WHITE, white_slider_3cyc(f1)) &&
                                         ch.play_with_lift(WHITE, Move(afh, afh3)) &&
                                         run_r2_rs(ch, true, false, wp, bp, push6, 0, BLACK, std::nullopt, Move(afh3, e.to)) &&
                                         ch.pos().state_key() == v.state_key();
                                } else if (mover == WHITE && f1 == W_R4_F) {
                                    ok = ch.play_with_lift(WHITE, Move(e.from, mid)) &&
                                         run_r2_rs(ch, false, false, wp, bp, push6, bb_sq(mid), BLACK, Move(mid, e.to)) &&
                                         ch.pos().state_key() == v.state_key();
                                } else if (mover == BLACK && f1 == B_SWAP_F) {
                                    int afh = B_CAP1.from, afh6 = make_sq(sq_file(afh), 5);
                                    ok = ch.play_with_lift(BLACK, Move(e.from, mid)) &&
                                         ch.play_seq_for(BLACK, black_slider_3cyc(f1)) &&
                                         ch.play_with_lift(BLACK, Move(afh, afh6)) &&
                                         run_r2_rs(ch, false, true, wp, bp, push6, 0, WHITE, std::nullopt, std::nullopt, Move(afh6, e.to)) &&
                                         ch.pos().state_key() == v.state_key();
                                } else if (mover == BLACK) {
                                    ok = ch.play_with_lift(BLACK, Move(e.from, mid)) &&
                                         ch.play_with_lift(BLACK, Move(mid, e.to)) &&
                                         run_r2_rs(ch, false, false, wp, bp, push6, 0, WHITE) &&
                                         ch.pos().state_key() == v.state_key();
                                } else {
                                    ok = ch.play_with_lift(WHITE, Move(e.from, mid)) &&
                                         ch.play_with_lift(WHITE, Move(mid, e.to)) &&
                                         run_r2_rs(ch, false, false, wp, bp, push6, 0, BLACK) &&
                                         ch.pos().state_key() == v.state_key();
                                }
                            } else if (pt == PAWN && ((mover == WHITE && r1 == 2 && r2 == 3) ||
                                                      (mover == BLACK && r1 == 5 && r2 == 4))) {
                                int home = make_sq(f1, (mover == WHITE) ? 1 : 6);
                                std::vector<Move> wp2 = wp, bp2 = bp;
                                auto& vec = (mover == WHITE) ? wp2 : bp2;
                                vec.erase(std::remove(vec.begin(), vec.end(), Move(home, e.from)), vec.end());
                                ok = ch.play_with_lift(mover, Move(home, e.to)) &&
                                     run_r2_rs(ch, false, false, wp2, bp2, push6, 0, !mover) &&
                                     ch.pos().state_key() == v.state_key();
                            } else if (pt == PAWN && e.from == STEP6.to && r2 == 6) {
                                // `X4b` (`d6xc7/d6xe7` or `c6xb7/c6xd7`) -> Pawn-Pre-Push Injection!
                                int tgt6 = make_sq(sq_file(e.to), 5);
                                bool sw_b = (sq_file(e.to) == B_SWAP_F);
                                Move bc1 = sw_b ? B_CAP2 : B_CAP1, bc2 = sw_b ? B_CAP1 : B_CAP2;
                                ok = ch.play_with_lift(BLACK, Move(e.to, tgt6)) &&
                                     (sw_b ? (exec_sac(ch, BLACK, bc1, 0, G1) && exec_sac(ch, WHITE, W_CAP1, 0, G8))
                                           : (exec_sac(ch, WHITE, W_CAP1, 0, G8) && exec_sac(ch, BLACK, bc1, 0, G1)));
                                uint64_t pres = bb_sq(W_CAP2.to) | bb_sq(bc2.to) | bb_sq(rs.side);
                                for (Move m : wp) pres |= bb_sq(m.to);
                                for (Move m : bp) pres |= bb_sq(m.to);
                                if (ok) ok = vacate_knight(ch, WHITE, G1, pres) && vacate_knight(ch, WHITE, B1, pres) &&
                                             vacate_knight(ch, BLACK, G8, pres) && vacate_knight(ch, BLACK, B8, pres);
                                if (ok && rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m); }
                                bool start_side = rs.end_side; // 2 toggles after MEET -> same side!
                                if (ok) ok = start_side ? ch.play_with_lift(BLACK, sh_out) : ch.play_seq_for(BLACK, {sh_out, sh_in});
                                uint64_t avr = start_side ? bb_sq(rs.side) : 0ULL;
                                for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                if (!rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr); }
                                if (ok && sync_double_death(ch, W_CAP2, bc2, avr) && ch.pos().turn == WHITE) {
                                    ch.push(MEET);
                                    ch.push(start_side ? sh_in : sh_out);
                                    ch.push(Move(MEET.to, tgt6));
                                    ch.push(start_side ? sh_out : sh_in);
                                    ch.push(Move(tgt6, e.to));
                                    ok = (ch.pos().state_key() == v.state_key());
                                } else ok = false;
                            } else if (pt == PAWN && mover == BLACK && push6 && e.to == STEP6.to && r1 == 6) {
                                // `X3c` (`c7xd6/e7xd6` or `b7xc6/d7xc6`) -> Direct Knight Liquidation + `rs` strip!
                                int w_p = W_CAP1.from, b_p = B_CAP1.from, b_push = is_w2 ? A6 : F5;
                                int tgt = STEP6.to, ww = is_w2 ? E5 : B5, bp_s = is_w2 ? D4 : E4;
                                for (int eb = 0; eb <= 1 && !ok; ++eb) {
                                    Choreographer chx(!orig_start);
                                    bool okx = true;
                                    int bcap = eb ? b_push : b_p;
                                    if (eb) okx = chx.play_with_lift(BLACK, Move(b_p, b_push));
                                    if (okx) okx = chx.walk_knight(WHITE, G1, bcap, bb_sq(w_p), false, true);
                                    if (okx) okx = chx.walk_knight(BLACK, B8, w_p, bb_sq(bcap), false, true);
                                    uint64_t pres = bb_sq(bcap) | bb_sq(w_p) | bb_sq(tgt) | bb_sq(rs.side);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    for (Move m : bp) pres |= bb_sq(m.to);
                                    if (okx) okx = vacate_knight(chx, BLACK, G8, pres) && vacate_knight(chx, WHITE, B1, pres);
                                    if (okx) okx = rs.end_side ? chx.play_with_lift(BLACK, sh_out, bb_sq(bcap)|bb_sq(w_p))
                                                               : chx.play_seq_for(BLACK, {sh_out, sh_in}, bb_sq(bcap)|bb_sq(w_p));
                                    uint64_t occ = bb_sq(bcap) | bb_sq(w_p) | (rs.end_side ? bb_sq(rs.side) : 0ULL);
                                    for (Move m : wp) if (okx) okx = chx.play_with_lift(WHITE, m, occ);
                                    for (Move m : bp) if (okx) okx = chx.play_with_lift(BLACK, m, occ);
                                    int mk = is_w2 ? D5 : C5;
                                    if (okx) okx = chx.walk_knight(BLACK, w_p, mk, occ) &&
                                                   chx.walk_knight(WHITE, bcap, mk, rs.end_side ? bb_sq(rs.side) : 0ULL, false, true);
                                    auto only = [&](Color c) { return std::countr_zero(chx.pos().pieces(c, KNIGHT)); };
                                    if (okx) okx = chx.walk_knight(BLACK, only(BLACK), mk, rs.end_side ? bb_sq(rs.side) : 0ULL, false, true) &&
                                                   chx.walk_knight(WHITE, only(WHITE), ww, bb_sq(tgt) | (rs.end_side ? bb_sq(rs.side) : 0ULL), false, false, bb_sq(bp_s)) &&
                                                   chx.walk_knight(BLACK, only(BLACK), bp_s, bb_sq(tgt) | (rs.end_side ? bb_sq(rs.side) : 0ULL), false, false, bb_sq(ww));
                                    if (okx && chx.pos().turn == BLACK && only(WHITE) == ww && only(BLACK) == bp_s) {
                                        chx.push(Move(bp_s, tgt)); chx.push(Move(ww, tgt)); chx.push(e);
                                        if (chx.pos().state_key() == v.state_key()) { ch = std::move(chx); ok = true; }
                                    }
                                }
                            } else if (pt == KING) {
                                if (mover == WHITE && !is_w2) {
                                    std::vector<Move> wp2 = wp;
                                    wp2.erase(std::remove(wp2.begin(), wp2.end(), Move(F2, F3)), wp2.end());
                                    std::vector<Move> kp = {Move(E1,F2),Move(F2,E3),Move(E3,D3),Move(D3,E4),Move(E4,E3),Move(E3,F2)};
                                    ok = ch.play_with_lift(WHITE, Move(F2, F3)) && ch.play_seq_for(WHITE, kp) &&
                                         run_r2_rs(ch, false, false, wp2, bp, push6, bb_sq(F2), BLACK) &&
                                         ch.pos().state_key() == v.state_key();
                                } else if (mover == WHITE && is_w2) {
                                    // W2 `Ke1-f2`: `f2xe3`, `e1-f2-f3-g3-f2` (4 moves = +3 ODD!), then `b6xc5..`!
                                    ok = exec_sac(ch, WHITE, W_CAP1, 0, G8) &&
                                         ch.play_seq_for(WHITE, {Move(E1,F2),Move(F2,F3),Move(F3,G3),Move(G3,F2)}) &&
                                         exec_sac(ch, BLACK, B_CAP1, bb_sq(F2), G1);
                                    uint64_t av2 = bb_sq(F2);
                                    uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    for (Move m : bp) pres |= bb_sq(m.to);
                                    if (ok) ok = vacate_knight(ch, WHITE, G1, pres, av2) && vacate_knight(ch, WHITE, B1, pres, av2) &&
                                                 vacate_knight(ch, BLACK, G8, pres, av2) && vacate_knight(ch, BLACK, B8, pres, av2);
                                    if (ok && rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, av2); }
                                    bool need_s = rs.end_side ^ push6;
                                    if (ok) ok = need_s ? ch.play_with_lift(BLACK, sh_out, av2) : ch.play_seq_for(BLACK, {sh_out, sh_in}, av2);
                                    uint64_t avr = av2 | (need_s ? bb_sq(rs.side) : 0ULL);
                                    for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                    if (!rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr); }
                                    if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                        ch.push(MEET);
                                        if (push6) { ch.push(need_s ? sh_in : sh_out); ch.push(STEP6); }
                                        ok = (ch.pos().state_key() == v.state_key());
                                    } else ok = false;
                                } else if (mover == BLACK && !is_w2) {
                                    // W1 `Ke8-f7`: `f7xe6`, `e8-f7-f6-g6-f7` (4 moves = +3 ODD!)
                                    ok = exec_sac(ch, BLACK, B_CAP1, 0, G1) &&
                                         ch.play_seq_for(BLACK, {Move(E8,F7),Move(F7,F6),Move(F6,G6),Move(G6,F7)}) &&
                                         exec_sac(ch, WHITE, W_CAP1, bb_sq(F7), G8);
                                    uint64_t av2 = bb_sq(F7);
                                    uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    for (Move m : bp) pres |= bb_sq(m.to);
                                    if (ok) ok = vacate_knight(ch, WHITE, G1, pres, av2) && vacate_knight(ch, WHITE, B1, pres, av2) &&
                                                 vacate_knight(ch, BLACK, G8, pres, av2) && vacate_knight(ch, BLACK, B8, pres, av2);
                                    int tog = (push6 ? 1 : 0) + 1;
                                    bool need_s = rs.end_side ^ ((tog & 1) != 0);
                                    if (ok) ok = need_s ? ch.play_with_lift(BLACK, sh_out, av2) : ch.play_seq_for(BLACK, {sh_out, sh_in}, av2);
                                    uint64_t avr = av2 | (need_s ? bb_sq(rs.side) : 0ULL);
                                    for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                    for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr);
                                    if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                        ch.push(MEET);
                                        bool cs = need_s;
                                        if (push6) { ch.push(cs ? sh_in : sh_out); cs = !cs; ch.push(STEP6); }
                                        ch.push(cs ? sh_in : sh_out);
                                        ok = (ch.pos().state_key() == v.state_key());
                                    } else ok = false;
                                } else {
                                    // W2 `Ke8-f7` (`f7-f6` in bp): `f7-f6`, `e8-f7-g6-g5-f5-g6-f7` (6 moves = +5 ODD!)
                                    std::vector<Move> bp2 = bp;
                                    bp2.erase(std::remove(bp2.begin(), bp2.end(), Move(F7, F6)), bp2.end());
                                    std::vector<Move> kp6 = {Move(E8,F7),Move(F7,G6),Move(G6,G5),Move(G5,F5),Move(F5,G6),Move(G6,F7)};
                                    ok = ch.play_with_lift(BLACK, Move(F7, F6)) && ch.play_seq_for(BLACK, kp6) &&
                                         run_r2_rs(ch, false, false, wp, bp2, push6, bb_sq(F7), WHITE) &&
                                         ch.pos().state_key() == v.state_key();
                                }
                            } else if (pt == ROOK) {
                                // Open `a`-file `Ra1` (W1) or `ra8` (W2) — wait: `Ra1` in W1, `ra8` in W2!
                                if (mover == WHITE && e.from == A1 && !is_w2) {
                                    if (e.to == B1) {
                                        ok = exec_sac(ch, WHITE, W_CAP1, 0, G8) &&
                                             ch.play_seq_for(WHITE, {Move(A1,A2),Move(A2,A3),Move(A3,A1)}) &&
                                             exec_sac(ch, BLACK, B_CAP1, 0, B1);
                                        if (ok && ch.pos().has_piece(B1)) ok = vacate_knight(ch, WHITE, B1);
                                        if (ok) ok = ch.play_with_lift(WHITE, Move(A1, B1));
                                        uint64_t av2 = bb_sq(B1);
                                        uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        if (ok) ok = vacate_knight(ch, WHITE, G1, pres, av2) &&
                                                     vacate_knight(ch, BLACK, G8, pres, av2) && vacate_knight(ch, BLACK, B8, pres, av2);
                                        if (ok && rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, av2); }
                                        bool need_s = rs.end_side ^ push6;
                                        if (ok) ok = need_s ? ch.play_with_lift(BLACK, sh_out, av2) : ch.play_seq_for(BLACK, {sh_out, sh_in}, av2);
                                        uint64_t avr = av2 | (need_s ? bb_sq(rs.side) : 0ULL);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                        if (!rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr); }
                                        if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            if (push6) { ch.push(need_s ? sh_in : sh_out); ch.push(STEP6); }
                                            ok = (ch.pos().state_key() == v.state_key());
                                        } else ok = false;
                                    } else {
                                        int rmid = (e.to == A2) ? A3 : A2;
                                        uint64_t av2 = BB_FILE_A;
                                        ok = exec_sac(ch, WHITE, W_CAP1, 0, G8) &&
                                             ch.play_with_lift(WHITE, Move(A1, rmid), av2) &&
                                             exec_sac(ch, BLACK, B_CAP1, av2, G1);
                                        uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        if (ok) ok = vacate_knight(ch, WHITE, G1, pres, av2) && vacate_knight(ch, WHITE, B1, pres, av2) &&
                                                     vacate_knight(ch, BLACK, G8, pres, av2) && vacate_knight(ch, BLACK, B8, pres, av2);
                                        if (ok && rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, av2); }
                                        int tog = (push6 ? 1 : 0) + 1; // +1 before rmid->e.to!
                                        bool need_s = rs.end_side ^ ((tog & 1) != 0);
                                        if (ok) ok = need_s ? ch.play_with_lift(BLACK, sh_out, av2) : ch.play_seq_for(BLACK, {sh_out, sh_in}, av2);
                                        uint64_t avr = av2 | (need_s ? bb_sq(rs.side) : 0ULL);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                        if (!rs.is_p3) { for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr); }
                                        if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            bool cs = need_s;
                                            if (push6) { ch.push(cs ? sh_in : sh_out); cs = !cs; ch.push(STEP6); }
                                            ch.push(cs ? sh_in : sh_out);
                                            ch.push(Move(rmid, e.to));
                                            ok = (ch.pos().state_key() == v.state_key());
                                        } else ok = false;
                                    }
                                } else if (mover == BLACK && e.from == A8 && is_w2) {
                                    // W2 Black `ra8` (`BK=0` shuttle is `rh8 <-> rg8`!)
                                    if (e.to == B8) {
                                        ok = exec_sac(ch, BLACK, B_CAP1, 0, G1) &&
                                             ch.play_seq_for(BLACK, {Move(A8,A7),Move(A7,A6),Move(A6,A8)}) &&
                                             exec_sac(ch, WHITE, W_CAP1, 0, B8);
                                        uint64_t pres = bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        if (ok) ok = vacate_knight(ch, WHITE, G1, pres) && vacate_knight(ch, WHITE, B1, pres) &&
                                                     vacate_knight(ch, BLACK, G8, pres) && vacate_knight(ch, BLACK, B8, pres);
                                        bool need_s = rs.end_side ^ push6;
                                        if (ok) ok = need_s ? ch.play_with_lift(BLACK, sh_out) : ch.play_seq_for(BLACK, {sh_out, sh_in});
                                        uint64_t avr = need_s ? bb_sq(rs.side) : 0ULL;
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                        for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr);
                                        if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            if (push6) { ch.push(need_s ? sh_in : sh_out); ch.push(STEP6); }
                                            ch.push(Move(A8, B8));
                                            ok = (ch.pos().state_key() == v.state_key());
                                        } else ok = false;
                                    } else {
                                        int rmid = (e.to == A7) ? A6 : A7;
                                        uint64_t av2 = BB_FILE_A;
                                        ok = exec_sac(ch, BLACK, B_CAP1, 0, G1) &&
                                             ch.play_with_lift(BLACK, Move(A8, rmid), av2) &&
                                             exec_sac(ch, WHITE, W_CAP1, av2, G8);
                                        uint64_t pres = av2 | bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side);
                                        for (Move m : wp) pres |= bb_sq(m.to);
                                        for (Move m : bp) pres |= bb_sq(m.to);
                                        if (ok) ok = vacate_knight(ch, WHITE, G1, pres, av2) && vacate_knight(ch, WHITE, B1, pres, av2) &&
                                                     vacate_knight(ch, BLACK, G8, pres, av2) && vacate_knight(ch, BLACK, B8, pres, av2);
                                        bool need_s = rs.end_side ^ push6;
                                        if (ok) ok = need_s ? ch.play_with_lift(BLACK, sh_out, av2) : ch.play_seq_for(BLACK, {sh_out, sh_in}, av2);
                                        uint64_t avr = av2 | (need_s ? bb_sq(rs.side) : 0ULL);
                                        for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                        for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr);
                                        if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                            ch.push(MEET);
                                            if (push6) { ch.push(need_s ? sh_in : sh_out); ch.push(STEP6); }
                                            ch.push(Move(rmid, e.to));
                                            ok = (ch.pos().state_key() == v.state_key());
                                        } else ok = false;
                                    }
                                } else if (is_x8a) {
                                    // R2-3 (`X8a_ROOK_LAST_CR_F_VAC` — ALL 16 exits in W1!):
                                    // Black's other rook drops cr_B -> 0 while f7 is dead (Guard G1 exit!).
                                    // Close via 5-move King cycle `{Ke8-f7, Kf7-f6, Kf6-g6, Kg6-f7, Kf7-e8}` (5 moves = ODD!)
                                    // right after `f7xe6` vacates `f7` (drops BK=BQ=0 matching v.castling exactly!), then hold `e` LAST!
                                    ok = exec_sac(ch, BLACK, B_CAP1, 0, G1) &&
                                         ch.play_seq_for(BLACK, {Move(E8,F7),Move(F7,F6),Move(F6,G6),Move(G6,F7),Move(F7,E8)}) &&
                                         exec_sac(ch, WHITE, W_CAP1, 0, G8);
                                    uint64_t pres = bb_sq(W_CAP2.to) | bb_sq(B_CAP2.to) | bb_sq(rs.side) | bb_sq(e.to);
                                    for (Move m : wp) pres |= bb_sq(m.to);
                                    for (Move m : bp) pres |= bb_sq(m.to);
                                    if (ok) ok = vacate_knight(ch, WHITE, G1, pres) && vacate_knight(ch, WHITE, B1, pres) &&
                                                 vacate_knight(ch, BLACK, G8, pres) && vacate_knight(ch, BLACK, B8, pres);
                                    bool need_s = rs.end_side ^ push6;
                                    if (ok && need_s) ok = ch.play_with_lift(BLACK, sh_out);
                                    uint64_t avr = need_s ? bb_sq(rs.side) : 0ULL;
                                    for (Move m : wp) if (ok) ok = ch.play_with_lift(WHITE, m, avr);
                                    for (Move m : bp) if (ok) ok = ch.play_with_lift(BLACK, m, avr);
                                    if (ok && sync_double_death(ch, W_CAP2, B_CAP2, avr) && ch.pos().turn == WHITE) {
                                        ch.push(MEET);
                                        if (push6) { ch.push(need_s ? sh_in : sh_out); ch.push(STEP6); }
                                        ch.push(e); // `h8g8` or `a8b8` LAST -> stm=WHITE!
                                        ok = (ch.pos().state_key() == v.state_key());
                                    } else ok = false;
                                }
                            }
                            if (ok) { ++r2_132_closed; if (is_x8a) ++r2_x8a_closed; }
                            else {
                                std::cerr << "FAIL R2-132 " << (is_w2 ? "W2 " : "W1 ") << rs.lbl
                                          << " p6=" << p6 << " m=" << mask << " stm=" << (stm==WHITE?"W":"B")
                                          << " e=" << e.to_uci() << (is_x8a ? " [X8a]" : "") << "\n";
                            }
                            if (ok) {
                                Position p1 = replay_and_verify(orig_start, g_o, true);
                                Position p2 = replay_and_verify(!orig_start, ch.history, true);
                                assert(p1.state_key() == p2.state_key());
                                std::string tag = is_x8a ? "Q3-5(R2-BQ0/BK0-X8a)" : "Q3-5(R2-BQ0/BK0-Exhaustive)";
                                st.by_tag[tag]++;
                                st.total++; st.closed++;
                                st.dump << tag << "|" << (is_w2?"W2_":"W1_") << rs.lbl << "_" << e.to_uci() << "|"
                                        << (orig_start==WHITE?"W":"B") << "|" << moves_to_str(g_o) << "|"
                                        << (!orig_start==WHITE?"W":"B") << "|" << moves_to_str(ch.history) << "\n";
                            } else { st.total++; st.failed++; }
                        }
                    }
                }
            }
        }
    }
    std::cout << "  Exhaustive BQ=0/BK=0 White-Starved Regime-II (K_2 + P_3, exact P1 Guard G1-G3): "
              << r2_132_states << " states, " << r2_132_closed << " / " << r2_132_exits
              << " exits CLOSED (incl. " << r2_x8a_closed << " / 16 X8a)!\n";
    assert(r2_132_states == 132 && r2_132_exits == 2392 && r2_132_closed == 2392 && r2_x8a_closed == 16);

    // Part B: Starved `X9b` (Unsealed `WK=0` AND `G3-Seal(h1)`)!
    {
        // B1: Unsealed Starved `X9b` (White starved via `a7xb6, f7xe6`, `WK=0`, Black plays `Nxf1`!)
        Choreographer ch_u(WHITE);
        assert(vacate_knight(ch_u, WHITE, G1));
        assert(ch_u.play_seq_for(WHITE, {Move(H1, G1), Move(G1, H1)})); // WK=0!
        assert(exec_sac(ch_u, BLACK, Move(A7, B6), 0, B1));
        assert(ch_u.walk_knight(BLACK, B8, E3, bb_sq(F7))); // park B8 1 hop from F1!
        assert(ch_u.walk_knight(WHITE, ch_u.pick_knight(WHITE), E6, bb_sq(E3) | bb_sq(F7)));
        assert(ch_u.pos().turn == BLACK);
        ch_u.push(Move(F7, E6)); // White now has 0 knights (`w_rev` = `Rh1-g1`? Wait: `Rh1-g1` IS a shuttle if WK=0!
        // To make White genuinely STARVED with `WK=0`, keep `Ng1` TRAPPED on `g1` by `f2-f3 + h2-h3` -> wait, `Rh1` on `h1` with `h2-h3` has `Rh1-h2`!
        // Thus the ONLY truly White-starved `X9b` (`WK=0`) IS **`G3-Seal(h1)`** (`Wh1@h1 + Rg1 + h2xg3`, `Rh1` blocked on `g1` AND `Wh1` sealed on `h1`!)!
        // Still test BOTH unsealed `w_N=0, WK=0` AND `G3-Seal(h1)` `w_rev=0` `X9b`!)
        ch_u.push(Move(A2, A3));
        ch_u.push(Move(E3, F1)); // `X9b: Nxe3xf1` (`WK=0`, `|W_N|=0`)!
        Position v = replay_and_verify(WHITE, ch_u.history, true);
        assert(v.mailbox[F1] == -int(KNIGHT) && v.castling == (WQ | BK | BQ));
        Choreographer ch(BLACK);
        bool ok = ch.walk_knight(BLACK, B8, F1, 0, false, true) && // kills Bf1 FIRST!
                  ch.walk_knight(BLACK, F1, E3) &&
                  ch.walk_knight(WHITE, G1, F3, bb_sq(E3)) &&
                  ch.play_seq_for(WHITE, {Move(H1, G1), Move(G1, F1), Move(F1, H1)}, bb_sq(E3)) && // Rh1-g1-f1-h1!
                  exec_sac(ch, BLACK, Move(A7, B6), bb_sq(E3), B1) &&
                  ch.walk_knight(WHITE, F3, E6, bb_sq(E3) | bb_sq(F7));
        if (ok && ch.pos().turn == BLACK) {
            ch.push(Move(F7, E6)); ch.push(Move(A2, A3)); ch.push(Move(E3, F1));
            ok = (ch.pos().state_key() == v.state_key());
        } else ok = false;
        st.record("Q3-5(Starved-X9b):Unsealed", ok, "X9b Nxf1 (W_N=0, WK=0)", WHITE, ch_u.history, BLACK, ch.history);

        // B2: `G3-Seal(h1)` Truly White-Starved `X9b` (`Wh1@h1 + Rg1 + h2xg3 + a7xb6`, `w_rev == 0`, `Nxf1`!)
        Choreographer ch_s(WHITE);
        assert(ch_s.walk_knight(WHITE, G1, F3));
        assert(ch_s.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3)));
        assert(ch_s.walk_knight(WHITE, F3, H1, bb_sq(G1)));
        assert(exec_sac(ch_s, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8));
        assert(ch_s.walk_knight(BLACK, B8, E3, bb_sq(G1) | bb_sq(H1)));
        assert(ch_s.walk_knight(WHITE, B1, B6, bb_sq(G1) | bb_sq(H1) | bb_sq(A7), false, false, bb_sq(E3)));
        assert(ch_s.pos().turn == BLACK);
        ch_s.push(Move(A7, B6)); // White is now 100% STARVED (`Wh1` sealed, `Rg1` sealed, `Nb1` dead, `w_rev == 0`!)
        Position u_s = replay_and_verify(WHITE, ch_s.history, true);
        assert(count_reversible_cr_moves(u_s, WHITE) == 0);
        ch_s.push(Move(A2, A3));
        ch_s.push(Move(E3, F1)); // `X9b: Ne3xf1` on G3-Seal(h1) while White is 100% STARVED!
        Position v_s = replay_and_verify(WHITE, ch_s.history, true);
        // Close via Retroactive Pre-Seal `Rh1-g1-f1-h1` BEFORE `h2xg3` seals `h1`!
        Choreographer ch2(BLACK);
        bool ok2 = ch2.walk_knight(BLACK, B8, F1, 0, false, true) &&
                   ch2.walk_knight(BLACK, F1, E3) &&
                   ch2.walk_knight(WHITE, G1, F3, bb_sq(E3)) &&
                   ch2.play_seq_for(WHITE, {Move(H1, G1), Move(G1, F1), Move(F1, H1)}, bb_sq(E3)) &&
                   ch2.play_with_lift(WHITE, Move(H1, G1), bb_sq(F3) | bb_sq(E3)) &&
                   ch2.walk_knight(WHITE, F3, H1, bb_sq(G1) | bb_sq(E3)) &&
                   exec_sac(ch2, WHITE, Move(H2, G3), bb_sq(G1) | bb_sq(H1), G8, bb_sq(E3)) &&
                   ch2.walk_knight(WHITE, B1, B6, bb_sq(G1) | bb_sq(H1) | bb_sq(A7), false, false, bb_sq(E3));
        if (ok2 && ch2.pos().turn == BLACK) {
            ch2.push(Move(A7, B6)); ch2.push(Move(A2, A3)); ch2.push(Move(E3, F1));
            ok2 = (ch2.pos().state_key() == v_s.state_key());
        } else ok2 = false;
        st.record("Q3-5(Starved-X9b):G3-Seal(h1)", ok2, "G3-Seal(h1) w_rev=0 X9b Nxf1", WHITE, ch_s.history, BLACK, ch2.history);
    }

    // Part C: `G3-Seal(a1)` Truly White-Starved `X9a` (`Wa1@a1 + Rb1 + a2xb3 + h7xg6`, `w_rev == 0`, `Na2xc1`!)
    {
        Choreographer ch_a(WHITE);
        assert(ch_a.walk_knight(WHITE, B1, C3));
        assert(ch_a.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3)));
        assert(ch_a.walk_knight(WHITE, C3, A1, bb_sq(B1)));
        assert(exec_sac(ch_a, WHITE, Move(A2, B3), bb_sq(B1) | bb_sq(A1), G8));
        assert(ch_a.walk_knight(BLACK, B8, A2, bb_sq(B1) | bb_sq(A1)));
        assert(ch_a.walk_knight(WHITE, G1, G6, bb_sq(B1) | bb_sq(A1) | bb_sq(H7), false, false, bb_sq(A2)));
        assert(ch_a.pos().turn == BLACK);
        ch_a.push(Move(H7, G6)); // White 100% STARVED (`w_rev == 0`!)
        Position u_a = replay_and_verify(WHITE, ch_a.history, true);
        assert(count_reversible_cr_moves(u_a, WHITE) == 0);
        ch_a.push(Move(H2, H3));
        ch_a.push(Move(A2, C1)); // `X9a: Na2xc1` on G3-Seal(a1) while White 100% starved!
        Position v_a = replay_and_verify(WHITE, ch_a.history, true);

        // Close via Retroactive Pre-Seal `Qd1-c1-b1-d1` BEFORE `a2xb3` seals `a1`!
        Choreographer ch2(BLACK);
        bool ok2 = ch2.walk_knight(BLACK, B8, C1, 0, false, true) && // kills Bc1 FIRST!
                   ch2.walk_knight(BLACK, C1, B4) &&
                   ch2.walk_knight(WHITE, B1, C3, bb_sq(B4)) &&
                   ch2.play_seq_for(WHITE, {Move(D1, C1), Move(C1, B1), Move(B1, D1)}, bb_sq(B4)) &&
                   ch2.play_with_lift(WHITE, Move(A1, B1), bb_sq(C3) | bb_sq(B4)) &&
                   ch2.walk_knight(WHITE, C3, A1, bb_sq(B1) | bb_sq(B4)) &&
                   exec_sac(ch2, WHITE, Move(A2, B3), bb_sq(B1) | bb_sq(A1) | bb_sq(B4), G8) &&
                   ch2.walk_knight(BLACK, B4, A2, bb_sq(B1) | bb_sq(A1)) &&
                   ch2.walk_knight(WHITE, G1, G6, bb_sq(B1) | bb_sq(A1) | bb_sq(H7), false, false, bb_sq(A2));
        if (ok2 && ch2.pos().turn == BLACK) {
            ch2.push(Move(H7, G6)); ch2.push(Move(H2, H3)); ch2.push(Move(A2, C1));
            ok2 = (ch2.pos().state_key() == v_a.state_key());
        } else ok2 = false;
        st.record("Q3-5(Starved-X9a):G3-Seal(a1)", ok2, "G3-Seal(a1) w_rev=0 X9a Nxc1", WHITE, ch_a.history, BLACK, ch2.history);
    }

    // Part D: Starved Open-`h`-File `O-O` (`Q2`'s `CE-2` when Black has `0` knights, BOTH `cr=k` AND `cr=0`!)
    for (bool drop_cr0 : {false, true}) {
        // Open `h`-file (`h2xg3`, `h7xg6`), `Bf1` dead, BOTH Black knights dead (`a2xb3, h2xg3`), `rh8` attacks `h1`!
        Choreographer ch_u(BLACK);
        if (drop_cr0) {
            assert(vacate_knight(ch_u, WHITE, B1));
            assert(ch_u.play_seq_for(WHITE, {Move(A1, B1), Move(B1, A1)}));
            assert(vacate_knight(ch_u, BLACK, B8));
            assert(ch_u.play_seq_for(BLACK, {Move(A8, B8), Move(B8, A8)}));
            assert(vacate_knight(ch_u, BLACK, G8));
            assert(ch_u.play_seq_for(BLACK, {Move(H8, G8), Move(G8, H8)}));
            assert(park_home(ch_u, WHITE) && park_home(ch_u, BLACK));
        }
        assert(ch_u.walk_knight(BLACK, G8, F1, 0, false, true)); // kills Bf1!
        assert(ch_u.walk_knight(BLACK, F1, B3, bb_sq(A2)));
        assert(ch_u.play_with_lift(WHITE, Move(A2, B3), bb_sq(B3))); // kills BN1!
        assert(exec_sac(ch_u, BLACK, Move(H7, G6), 0, G1));      // opens h7! (also vacates g1 for O-O!)
        assert(ch_u.walk_knight(BLACK, B8, G3, bb_sq(H2)));
        assert(ch_u.pos().turn == WHITE);
        ch_u.push(Move(H2, G3)); // kills BN2 & opens h2 -> `rh8` now attacks `h1` directly!
        ch_u.push(Move(A7, A6));
        Position u = replay_and_verify(BLACK, ch_u.history, true);
        if (!drop_cr0) assert(count_reversible_cr_moves(u, BLACK) == 0);
        Position v = u.push(Move(E1, G1)); // `O-O` with `rh8` attacking `h1` and `0` Black knights!
        assert(drop_cr0 ? (v.castling == 0) : (v.castling == (BK | BQ)));
        std::vector<Move> g_o = ch_u.history; g_o.push_back(Move(E1, G1));

        // Close via Retroactive Pre-`h7xg6` `O-O` + Corridor 5-Cycle BEFORE `h7xg6` opens `h`-file & BEFORE `h2xg3`!
        Choreographer ch(WHITE);
        bool ok = true;
        if (drop_cr0) {
            ok = vacate_knight(ch, WHITE, B1) && ch.play_seq_for(WHITE, {Move(A1,B1),Move(B1,A1)}) &&
                 vacate_knight(ch, BLACK, B8) && ch.play_seq_for(BLACK, {Move(A8,B8),Move(B8,A8)}) &&
                 vacate_knight(ch, BLACK, G8) && ch.play_seq_for(BLACK, {Move(H8,G8),Move(G8,H8)}) &&
                 park_home(ch, WHITE) && park_home(ch, BLACK);
        }
        std::vector<Move> corr5 = {Move(G1,H1), Move(F1,E1), Move(E1,G1), Move(G1,F1), Move(H1,G1)};
        if (ok) ok = ch.walk_knight(BLACK, G8, F1, 0, false, true) &&
                     ch.walk_knight(BLACK, F1, B3, bb_sq(A2)) &&
                     ch.play_with_lift(WHITE, Move(A2, B3), bb_sq(B3)) &&
                     ch.walk_knight(WHITE, G1, F3) && // vacate g1 for O-O while h7 STILL shields h1!
                     ch.play_with_lift(WHITE, Move(E1, G1), bb_sq(F3)) &&
                     ch.play_seq_for(WHITE, corr5, bb_sq(F3)) && // Corridor 5-cycle while h7 shields h1!
                     exec_sac(ch, BLACK, Move(H7, G6), 0, F3) && // NOW open h7!
                     ch.play_with_lift(BLACK, Move(A7, A6)) &&
                     ch.walk_knight(BLACK, B8, G3, bb_sq(H2));
        if (ok && ch.pos().turn == WHITE) { ch.push(Move(H2, G3)); ok = (ch.pos().state_key() == v.state_key()); }
        else ok = false;
        st.record(drop_cr0 ? "Q3-5(Starved-OO-CE2):cr=0" : "Q3-5(Starved-OO-CE2):cr=kq",
                  ok, drop_cr0 ? "Starved Open-h O-O (cr->0)" : "Starved Open-h O-O (cr=kq)",
                  BLACK, g_o, WHITE, ch.history);
    }

    // Part E: Starved Black-`nh1` on `X8c` (`CE-4c` + `0` Black shuttles: `nh1@h1 + Rg1 + h2xg3`, `nb8` dead on `g3`, `f2-f3`!)
    {
        Choreographer ch_u2(BLACK);
        assert(ch_u2.walk_knight(WHITE, G1, D4));
        assert(ch_u2.play_with_lift(WHITE, Move(H1, G1), bb_sq(D4)));
        assert(ch_u2.walk_knight(BLACK, G8, H1, bb_sq(D4) | bb_sq(G1)));
        assert(ch_u2.walk_knight(BLACK, B8, G3, bb_sq(D4) | bb_sq(G1) | bb_sq(H1) | bb_sq(H2)));
        assert(ch_u2.pos().turn == WHITE);
        ch_u2.push(Move(H2, G3));
        assert(count_reversible_cr_moves(ch_u2.pos(), BLACK) == 0);
        ch_u2.push(Move(A7, A6));
        Position v2 = ch_u2.pos().push(Move(F2, F3));
        std::vector<Move> g_o2 = ch_u2.history; g_o2.push_back(Move(F2, F3));

        Choreographer ch3(WHITE);
        bool ok3 = exec_sac(ch3, WHITE, Move(H2, G3), 0, B8) &&
                   ch3.play_seq_for(WHITE, {Move(H1, H2), Move(H2, H3), Move(H3, H1)}) &&
                   ch3.walk_knight(WHITE, G1, D4) &&
                   ch3.play_with_lift(WHITE, Move(H1, G1), bb_sq(D4)) &&
                   ch3.play_with_lift(WHITE, Move(F2, F3), bb_sq(D4) | bb_sq(G1)) &&
                   ch3.play_with_lift(BLACK, Move(A7, A6), bb_sq(D4) | bb_sq(G1)) &&
                   ch3.walk_knight(BLACK, G8, H1, bb_sq(D4) | bb_sq(G1));
        if (ok3) ok3 = (ch3.pos().state_key() == v2.state_key());
        st.record("Q3-5(Starved-X8c-CE4c):Black-nh1", ok3, "Starved X8c Black nh1@h1 + f2-f3", BLACK, g_o2, WHITE, ch3.history);
    }
}

int main() {
    RemStats st("/Users/computer/checkmate-work/tracks/universal_wb/p3_starved_door6/p3_q3_witnesses.txt");
    run_suite_q3_1(st);
    run_suite_q3_2(st);
    run_suite_q3_3(st);
    run_suite_q3_4(st);
    run_suite_q3_5(st);

    std::cout << "\n=== Q3 REMEDIATION TAG BREAKDOWN ===\n";
    for (const auto& [k, cnt] : st.by_tag) std::cout << "  " << k << " : " << cnt << "\n";
    std::cout << "\n==========================================================\n";
    std::cout << "P3 PART 3 (Q3 COLD-AUDIT REMEDIATION GRAND TOTAL):\n";
    std::cout << "  Total Cases Verified: " << st.closed << " / " << st.total
              << " CLOSED (" << st.failed << " FAILED)\n";
    std::cout << "==========================================================\n";
    return st.failed == 0 ? 0 : 1;
}
